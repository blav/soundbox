// Interactive simulator: drag the knobs, Space or a click on the switch changes the mode,
// the up and down arrows change the battery voltage.
#include <SDL.h>
#include <math.h>
#include <stdlib.h>

#include "sb_app.h"

#define W 760
#define H 560
static const SDL_Color COLOR[4] = {{255, 140, 0, 255}, {50, 205, 90, 255}, {60, 130, 255, 255}, {190, 90, 255, 255}};

static struct {
  float knob[SB_POT_COUNT];
  bool mode;
  int battery_mv;
  SDL_AudioDeviceID audio;
  SDL_Texture *screen;
} ui = {.knob = {0.6f, 0.5f, 0.5f, 0.3f}, .battery_mv = 3950};
static sb_app_t app;

static void live_controls(void *ctx, sb_raw_controls_t *out) {
  (void)ctx;
  for (int i = 0; i < SB_POT_COUNT; i++) out->pot[i] = (uint16_t)lrintf(ui.knob[i] * SB_ADC_MAX);
  out->mode_closed = ui.mode;
  out->battery_mv = (uint16_t)ui.battery_mv;
}
static void live_audio(void *ctx, const int16_t *x, size_t n) {
  (void)ctx;
  SDL_QueueAudio(ui.audio, x, (Uint32)(n * sizeof *x));
}
static void live_display(void *ctx, int y, int rows, const uint16_t *px) {
  (void)ctx;
  SDL_UpdateTexture(ui.screen, &(SDL_Rect){0, y, SB_LCD_SIZE, rows}, px, SB_LCD_SIZE * 2);
}
static uint64_t live_now(void *ctx) {
  (void)ctx;
  return SDL_GetPerformanceCounter() * 1000000ull / SDL_GetPerformanceFrequency();
}

static int knob_x(int i) { return 95 + 190 * i; }

static void disc(SDL_Renderer *r, int cx, int cy, int radius, SDL_Color c) {
  SDL_SetRenderDrawColor(r, c.r, c.g, c.b, 255);
  for (int y = -radius; y <= radius; y++) {
    int x = (int)sqrtf((float)(radius * radius - y * y));
    SDL_RenderDrawLine(r, cx - x, cy + y, cx + x, cy + y);
  }
}

static void draw(SDL_Renderer *r) {
  SDL_SetRenderDrawColor(r, 236, 232, 224, 255);
  SDL_RenderClear(r);
  for (int i = 0; i < SB_POT_COUNT; i++) {
    disc(r, knob_x(i), 100, 62, COLOR[i]);
    disc(r, knob_x(i), 100, 50, (SDL_Color){45, 45, 50, 255});
    float angle = (ui.knob[i] - 0.5f) * 4.712f; // 270 degrees
    disc(r, knob_x(i) + (int)(38 * sinf(angle)), 100 - (int)(38 * cosf(angle)), 7, (SDL_Color){255, 255, 255, 255});
  }
  SDL_SetRenderDrawColor(r, 45, 45, 50, 255);
  SDL_RenderFillRect(r, &(SDL_Rect){75, 320, 40, 90});
  disc(r, 95, ui.mode ? 340 : 390, 16, (SDL_Color){255, 255, 255, 255});
  disc(r, W / 2, 365, 168, (SDL_Color){20, 20, 22, 255});
  SDL_RenderCopy(r, ui.screen, NULL, &(SDL_Rect){W / 2 - 160, 205, 320, 320});
  SDL_RenderPresent(r);
}

int main(int argc, char **argv) {
  int frames_left = argc == 3 && !SDL_strcmp(argv[1], "--frames") ? atoi(argv[2]) : -1; // for automated tests
  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)) return SDL_Log("%s", SDL_GetError()), 1;
  SDL_Window *window = SDL_CreateWindow("Boîte à son", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, W, H, 0);
  SDL_Renderer *r = SDL_CreateRenderer(window, -1, 0);
  ui.screen = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGB565, SDL_TEXTUREACCESS_STREAMING, SB_LCD_SIZE, SB_LCD_SIZE);
  ui.audio = SDL_OpenAudioDevice(NULL, 0, &(SDL_AudioSpec){.freq = SB_SAMPLE_RATE, .format = AUDIO_S16SYS, .channels = 1, .samples = 512}, NULL, 0);
  if (!window || !r || !ui.screen || !ui.audio) return SDL_Log("%s", SDL_GetError()), 1;
  const sb_hal_t hal = {.audio_write = live_audio, .controls_read = live_controls, .display_push = live_display, .now_us = live_now};
  sb_app_init(&app, &hal, SB_MAX_OVERSAMPLE);
  SDL_PauseAudioDevice(ui.audio, 0);

  int drag = -1;
  Uint32 control_at = 0, display_at = 0;
  for (bool running = true; running && frames_left;) {
    for (SDL_Event e; SDL_PollEvent(&e);) {
      if (e.type == SDL_QUIT) running = false;
      if (e.type == SDL_KEYDOWN && !e.key.repeat && e.key.keysym.sym == SDLK_SPACE) ui.mode = !ui.mode;
      if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_UP && ui.battery_mv < 4200) ui.battery_mv += 50;
      if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_DOWN && ui.battery_mv > 3000) ui.battery_mv -= 50;
      if (e.type == SDL_MOUSEBUTTONUP) drag = -1;
      if (e.type == SDL_MOUSEBUTTONDOWN) {
        for (int i = 0; i < SB_POT_COUNT; i++)
          if (abs(e.button.x - knob_x(i)) < 62 && abs(e.button.y - 100) < 62) drag = i;
        if (e.button.x > 60 && e.button.x < 130 && e.button.y > 300 && e.button.y < 430) ui.mode = !ui.mode;
      }
      if (e.type == SDL_MOUSEMOTION && drag >= 0)
        ui.knob[drag] = fminf(1, fmaxf(0, ui.knob[drag] + (float)(e.motion.xrel - e.motion.yrel) / 250));
    }
    Uint32 now = SDL_GetTicks();
    if (now >= control_at) sb_app_control_step(&app), control_at = now + SB_CONTROL_PERIOD_MS;
    while (SDL_GetQueuedAudioSize(ui.audio) < 8 * SB_BLOCK * 2) sb_app_audio_step(&app);
    if (now >= display_at) {
      sb_app_display_step(&app), display_at = now + SB_DISPLAY_PERIOD_MS;
      draw(r);
      if (frames_left > 0) frames_left--;
    }
    SDL_Delay(2);
  }
  SDL_Quit();
  return 0;
}
