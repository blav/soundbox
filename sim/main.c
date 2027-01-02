// Runs scenarios on the real application with a fake HAL and a simulated clock.
// The scenario language is described in docs/simulator.md.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "analysis.h"
#include "files.h"
#include "sb_app.h"

#define MAX_ITEMS 256
#define REFERENCE_WINDOW (SB_SAMPLE_RATE / 4)
enum { MODE = SB_POT_COUNT, BATTERY, CONTROL_COUNT };
static const char *const CONTROL[CONTROL_COUNT] = {"volume", "a", "b", "c", "mode", "battery"};

typedef struct { int control; double t0, t1, v0, v1; } move_t;          // v: raw ADC value, 0/1 for the mode, mV for the battery
typedef struct { double t, ms; } stall_t;
typedef struct { double t; char name[32]; } shot_t;
typedef struct { int line; char metric[12]; double t0, t1, lo, hi; } expect_t;

typedef struct {
  char name[64];
  double duration, noise, lo, hi, bounce_ms;
  unsigned oversample;
  uint32_t random;
  move_t move[MAX_ITEMS];
  stall_t stall[MAX_ITEMS];
  shot_t shot[MAX_ITEMS];
  expect_t expect[MAX_ITEMS];
  double reboot[MAX_ITEMS];
  int moves, stalls, shots, expects, reboots;
  // simulated hardware
  uint64_t clock_us, pending_us;
  int16_t *audio;
  size_t samples, capacity;
  uint16_t screen[SB_LCD_SIZE * SB_LCD_SIZE];
  unsigned frames, saves;
  uint32_t memory;
} sim_t;

static sim_t sim;
static sb_app_t app;

static double random_unit(void) { // -1..1
  sim.random = sim.random * 1664525u + 1013904223u;
  return (double)(sim.random >> 8) / 8388608.0 - 1;
}

static double sim_time(void) { return (double)sim.samples / SB_SAMPLE_RATE; }

static double control_value(int control, double t, double *since) {
  double v = 0;
  for (int i = 0; i < sim.moves; i++) {
    const move_t *m = &sim.move[i];
    if (m->control != control || m->t0 > t) continue;
    v = t >= m->t1 ? m->v1 : m->v0 + (m->v1 - m->v0) * (t - m->t0) / (m->t1 - m->t0);
    *since = t - m->t0;
  }
  return v;
}

static void fake_controls(void *ctx, sb_raw_controls_t *out) {
  (void)ctx;
  double t = sim_time(), since = 0;
  for (int i = 0; i < SB_POT_COUNT; i++) {
    double v = control_value(i, t, &since) + sim.noise * random_unit();
    v = fmin(fmax(v, sim.lo), sim.hi); // pots that do not reach the rails
    out->pot[i] = (uint16_t)lrint(v);
  }
  double battery = control_value(BATTERY, t, &since);
  out->battery_mv = (uint16_t)(battery > 0 ? fmax(0, battery + sim.noise * random_unit()) : 0);
  out->mode_closed = control_value(MODE, t, &since) > 0.5;
  if (t > 0 && since * 1000 < sim.bounce_ms) out->mode_closed = random_unit() > 0;
}

static void fake_audio(void *ctx, const int16_t *x, size_t n) {
  (void)ctx;
  for (size_t i = 0; i < n && sim.samples < sim.capacity; i++) sim.audio[sim.samples++] = x[i];
  sim.clock_us += n * 1000000ull / SB_SAMPLE_RATE;
}

static void fake_display(void *ctx, int y, int rows, const uint16_t *px) {
  (void)ctx;
  memcpy(sim.screen + y * SB_LCD_SIZE, px, (size_t)rows * SB_LCD_SIZE * sizeof *px);
}

static uint32_t fake_load(void *ctx) {
  (void)ctx;
  return sim.memory;
}

static void fake_save(void *ctx, uint32_t word) {
  (void)ctx;
  sim.memory = word;
  sim.saves++;
}

static uint64_t fake_now(void *ctx) {
  (void)ctx;
  sim.clock_us += sim.pending_us;
  sim.pending_us = 0;
  return sim.clock_us + 1;
}

static void fail(const char *path, int line, const char *why) {
  fprintf(stderr, "%s:%d: %s\n", path, line, why);
  exit(2);
}

static int control_index(const char *s) {
  for (int i = 0; i < CONTROL_COUNT; i++)
    if (!strcmp(s, CONTROL[i])) return i;
  return -1;
}

// "0.5" is a position, "440hz" a frequency in the mode that is active at this point of the file.
static bool parse_value(int control, const char *s, int *mode, double *out) {
  if (control == MODE) {
    *mode = !strcmp(s, "xor");
    *out = *mode;
    return *mode || !strcmp(s, "wave");
  }
  char *end;
  double v = strtod(s, &end);
  if (end == s) return false;
  if (control == BATTERY) return *out = v, !*end && v >= 0 && v <= 5000;
  if (!strcmp(end, "hz")) {
    if (control == SB_POT_VOLUME || (!*mode && control != SB_POT_A)) return false;
    v = sb_hz_to_position(*mode ? SB_XOR_RANGE[control - SB_POT_A] : SB_WAVE_A, (float)v);
  } else if (*end || v < 0 || v > 1) {
    return false;
  }
  *out = sb_controls_raw_for((float)v);
  if (v == 0) *out = 0; // mechanical stops
  if (v == 1) *out = SB_ADC_MAX;
  return true;
}

static void parse(const char *path) {
  FILE *f = strcmp(path, "-") ? fopen(path, "r") : stdin;
  if (!f) fail(path, 0, "cannot open");
  memset(&sim, 0, sizeof sim);
  sim = (sim_t){.duration = 1, .hi = SB_ADC_MAX, .oversample = SB_MAX_OVERSAMPLE, .random = 1};
  const char *base = strrchr(path, '/');
  snprintf(sim.name, sizeof sim.name, "%s", strcmp(path, "-") ? base ? base + 1 : path : "stdin");
  sim.name[strcspn(sim.name, ".")] = 0;
  char text[256], w[7][32];
  int mode = 0;
  for (int line = 1; fgets(text, sizeof text, f); line++) {
    text[strcspn(text, "#")] = 0;
    int n = sscanf(text, "%31s %31s %31s %31s %31s %31s %31s", w[0], w[1], w[2], w[3], w[4], w[5], w[6]);
    if (n <= 0) continue;
    if (sim.moves == MAX_ITEMS || sim.stalls == MAX_ITEMS || sim.shots == MAX_ITEMS || sim.expects == MAX_ITEMS || sim.reboots == MAX_ITEMS)
      fail(path, line, "too many lines");
#define IS(keyword, count) (!strcmp(w[0], keyword) && n == (count) + 1)
    if (IS("duration", 1)) sim.duration = atof(w[1]);
    else if (IS("seed", 1)) sim.random = (uint32_t)atoi(w[1]);
    else if (IS("noise", 1)) sim.noise = atof(w[1]);
    else if (IS("range", 2)) sim.lo = atof(w[1]), sim.hi = atof(w[2]);
    else if (IS("bounce", 1)) sim.bounce_ms = atof(w[1]);
    else if (IS("oversample", 1)) sim.oversample = (unsigned)atoi(w[1]);
    else if (IS("stall", 2)) sim.stall[sim.stalls++] = (stall_t){atof(w[1]), atof(w[2])};
    else if (IS("reboot", 1)) sim.reboot[sim.reboots++] = atof(w[1]);
    else if (IS("shot", 2)) {
      shot_t *s = &sim.shot[sim.shots++];
      s->t = atof(w[1]);
      snprintf(s->name, sizeof s->name, "%s", w[2]);
    } else if (IS("set", 3) || IS("ramp", 5)) {
      bool ramp = n == 6;
      move_t m = {.control = control_index(w[ramp ? 3 : 2]), .t0 = atof(w[1]), .t1 = atof(w[ramp ? 2 : 1])};
      if (m.control < 0 || (ramp && (m.control == MODE || m.t1 <= m.t0)) ||
          !parse_value(m.control, w[ramp ? 4 : 3], &mode, &m.v0) || !parse_value(m.control, w[n - 1], &mode, &m.v1))
        fail(path, line, "bad control, time or value");
      sim.move[sim.moves++] = m;
    } else if (IS("expect", 5)) {
      expect_t *x = &sim.expect[sim.expects++];
      *x = (expect_t){.line = line, .t0 = atof(w[2]), .t1 = atof(w[3]), .lo = atof(w[4]), .hi = atof(w[5])};
      if (strlen(w[1]) >= sizeof x->metric) fail(path, line, "unknown metric");
      strcpy(x->metric, w[1]);
      if (x->t0 < 0 || x->t1 <= x->t0 || x->t1 > sim.duration) fail(path, line, "bad time window (put duration first)");
    } else fail(path, line, "syntax error");
  }
  if (f != stdin) fclose(f);
  if (sim.duration <= 0 || sim.duration > 600) fail(path, 0, "duration must be in 0..600 s");
  if (sim.lo < 0 || sim.hi > SB_ADC_MAX || sim.lo >= sim.hi) fail(path, 0, "bad range");
}

static bool measure(const expect_t *x, double *v) {
  size_t i = (size_t)(x->t0 * SB_SAMPLE_RATE), n = (size_t)(x->t1 * SB_SAMPLE_RATE) - i;
  static const struct { const char *name; double (*f)(const int16_t *, size_t); } METRIC[] = {
      {"peak", an_peak}, {"rms", an_rms}, {"dc", an_dc}, {"step", an_step},
      {"freq", an_freq}, {"centroid", an_centroid}, {"alias", an_alias}};
  for (size_t k = 0; k < sizeof METRIC / sizeof *METRIC; k++)
    if (!strcmp(x->metric, METRIC[k].name)) return *v = METRIC[k].f(sim.audio + i, n), true;
  // Totals of the whole run: the time window is ignored.
  if (!strcmp(x->metric, "clipped")) return *v = app.engine.clipped, true;
  if (!strcmp(x->metric, "late")) return *v = atomic_load(&app.late_blocks), true;
  if (!strcmp(x->metric, "frames")) return *v = sim.frames, true;
  if (!strcmp(x->metric, "battery")) return *v = atomic_load(&app.battery_level), true; // at the end
  if (!strcmp(x->metric, "empty")) return *v = app.battery.empty_mv, true;               // learned limits, at the end
  if (!strcmp(x->metric, "full")) return *v = app.battery.full_mv, true;
  if (!strcmp(x->metric, "saves")) return *v = sim.saves, true;
  return false;
}

static void join(char out[512], const char *dir, const char *suffix) { snprintf(out, 512, "%s/%s%s", dir, sim.name, suffix); }

static bool near(double x, double reference, double relative, double absolute) {
  return fabs(x - reference) <= relative * fabs(reference) + absolute;
}

// Level and brightness every 250 ms, with tolerances: exact samples differ between CPUs.
static int check_reference(const char *dir, bool update) {
  char path[512];
  join(path, dir, ".ref");
  FILE *f = fopen(path, update ? "w" : "r");
  if (!f) return printf("  FAIL no reference %s (run with -u)\n", path), 1;
  int failures = 0;
  for (size_t i = 0; i + REFERENCE_WINDOW <= sim.samples; i += REFERENCE_WINDOW) {
    double rms = an_rms(sim.audio + i, REFERENCE_WINDOW), centroid = an_centroid(sim.audio + i, REFERENCE_WINDOW), r, c;
    if (update) fprintf(f, "%.5f %.1f\n", rms, centroid);
    else if (fscanf(f, "%lf %lf", &r, &c) != 2 || !near(rms, r, 0.05, 0.002) || !near(centroid, c, 0.05, 20)) {
      printf("  FAIL reference at %.2f s: rms %.5f, centroid %.1f\n", (double)i / SB_SAMPLE_RATE, rms, centroid);
      failures++;
    }
  }
  fclose(f);
  return failures;
}

static int run(const char *path, const char *out, const char *golden, bool update) {
  parse(path);
  sim.capacity = (size_t)(sim.duration * SB_SAMPLE_RATE + 0.5);
  sim.audio = malloc((sim.capacity + 1) * sizeof *sim.audio);
  if (!sim.audio) abort();
  printf("%s\n", sim.name);
  const sb_hal_t hal = {.audio_write = fake_audio, .controls_read = fake_controls, .display_push = fake_display, .now_us = fake_now, .memory_load = fake_load, .memory_save = fake_save};
  sb_app_init(&app, &hal, sim.oversample);

  int failures = 0, shot = 0, reboot = 0;
  char file[512], reference[512], suffix[64];
  for (unsigned block = 0; sim.samples < sim.capacity; block++) {
    double t = sim_time(), block_s = (double)SB_BLOCK / SB_SAMPLE_RATE;
    if (reboot < sim.reboots && sim.reboot[reboot] <= t) sb_app_init(&app, &hal, sim.oversample), reboot++; // in time order
    if (block && block % (SB_MEMORY_PERIOD_MS / 5) == 0) sb_app_memory_step(&app);
    if (block && block % (SB_CONTROL_PERIOD_MS / 5) == 0) sb_app_control_step(&app);
    if (block % (SB_DISPLAY_PERIOD_MS / 5) == 0) sim.frames += sb_app_display_step(&app);
    for (; shot < sim.shots && sim.shot[shot].t <= t; shot++) { // shots must be in time order
      snprintf(suffix, sizeof suffix, "-%s.png", sim.shot[shot].name);
      join(file, out, suffix);
      if (!write_png(file, sim.screen, SB_LCD_SIZE, SB_LCD_SIZE)) abort();
      if (!golden) continue;
      join(reference, golden, suffix);
      if (update) write_png(reference, sim.screen, SB_LCD_SIZE, SB_LCD_SIZE);
      double d = compare_png(file, reference);
      if (d < 0 || d > 0.005) printf("  FAIL image %s differs from its reference (%.2f%%)\n", sim.shot[shot].name, d * 100), failures++;
    }
    for (int i = 0; i < sim.stalls; i++)
      if (sim.stall[i].t >= t && sim.stall[i].t < t + block_s) sim.pending_us += (uint64_t)(sim.stall[i].ms * 1000);
    sb_app_audio_step(&app);
  }
  if (shot < sim.shots) printf("  FAIL shot %s was not reached\n", sim.shot[shot].name), failures++;

  join(file, out, ".wav");
  if (!write_wav(file, sim.audio, sim.samples)) fail(file, 0, "cannot write");
  for (int i = 0; i < sim.expects; i++) {
    const expect_t *x = &sim.expect[i];
    double v;
    if (!measure(x, &v)) fail(path, x->line, "unknown metric");
    bool ok = v >= x->lo && v <= x->hi;
    printf("  %s line %d: %s %g..%g s = %.5g, expected %g..%g\n", ok ? "ok  " : "FAIL", x->line, x->metric, x->t0, x->t1, v, x->lo, x->hi);
    failures += !ok;
  }
  if (golden) failures += check_reference(golden, update);
  free(sim.audio);
  return failures;
}

int main(int argc, char **argv) {
  const char *out = "out", *golden = NULL;
  bool update = false;
  int failures = 0, scenarios = 0;
  for (int i = 1; i < argc; i++) {
    if (!strcmp(argv[i], "-o") && i + 1 < argc) out = argv[++i];
    else if (!strcmp(argv[i], "-g") && i + 1 < argc) golden = argv[++i];
    else if (!strcmp(argv[i], "-u")) update = true;
    else {
      mkdir(out, 0777);
      failures += run(argv[i], out, golden, update), scenarios++;
    }
  }
  if (!scenarios) return fprintf(stderr, "usage: soundbox-sim [-o DIR] [-g REFERENCE_DIR [-u]] SCENARIO|- ...\n"), 2;
  printf("%d failure(s)\n", failures);
  return failures > 0;
}
