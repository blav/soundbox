#include "analysis.h"

#include <complex.h>
#include <math.h>
#include <stdlib.h>

#include "sb_engine.h"

#define PI 3.14159265358979323846

double an_peak(const int16_t *x, size_t n) {
  double m = 0;
  for (size_t i = 0; i < n; i++) m = fmax(m, fabs(x[i] / 32768.0));
  return m;
}

double an_rms(const int16_t *x, size_t n) {
  double s = 0;
  for (size_t i = 0; i < n; i++) s += x[i] / 32768.0 * (x[i] / 32768.0);
  return n ? sqrt(s / (double)n) : 0;
}

double an_dc(const int16_t *x, size_t n) {
  double s = 0;
  for (size_t i = 0; i < n; i++) s += x[i] / 32768.0;
  return n ? s / (double)n : 0;
}

double an_step(const int16_t *x, size_t n) {
  double m = 0;
  for (size_t i = 1; i < n; i++) m = fmax(m, abs(x[i] - x[i - 1]) / 32768.0);
  return m;
}

static void fft(double complex *a, size_t n) {
  for (size_t i = 1, j = 0; i < n; i++) {
    size_t bit = n >> 1;
    for (; j & bit; bit >>= 1) j ^= bit;
    j ^= bit;
    if (i < j) {
      double complex t = a[i];
      a[i] = a[j], a[j] = t;
    }
  }
  for (size_t len = 2; len <= n; len <<= 1)
    for (size_t k = 0; k < len / 2; k++) {
      double complex w = cexp(-2 * PI * I * (double)k / (double)len);
      for (size_t i = k; i < n; i += len) {
        double complex u = a[i], v = a[i + len / 2] * w;
        a[i] = u + v, a[i + len / 2] = u - v;
      }
    }
}

// Power spectrum with a Blackman-Harris window. The FFT size is a power of two, at most 65536.
static double *spectrum(const int16_t *x, size_t n, size_t *size) {
  size_t N = 1024;
  while (N * 2 <= n && N < 65536) N *= 2;
  double complex *a = calloc(N, sizeof *a);
  double *p = calloc(N / 2, sizeof *p);
  if (!a || !p) abort();
  for (size_t i = 0; i < N && i < n; i++) {
    double t = 2 * PI * (double)i / (double)N;
    a[i] = x[i] / 32768.0 * (0.35875 - 0.48829 * cos(t) + 0.14128 * cos(2 * t) - 0.01168 * cos(3 * t));
  }
  fft(a, N);
  for (size_t i = 0; i < N / 2; i++) p[i] = creal(a[i] * conj(a[i]));
  free(a);
  *size = N;
  return p;
}

static double strongest_bin(const double *p, size_t half) {
  size_t m = 1;
  for (size_t i = 1; i + 1 < half; i++)
    if (p[i] > p[m]) m = i;
  if (p[m] < 1e-12) return 0;
  double l = log(p[m - 1] + 1e-30), c = log(p[m] + 1e-30), r = log(p[m + 1] + 1e-30);
  return (double)m + 0.5 * (l - r) / (l - 2 * c + r);
}

double an_freq(const int16_t *x, size_t n) {
  size_t N;
  double *p = spectrum(x, n, &N), bin = strongest_bin(p, N / 2);
  free(p);
  return bin * SB_SAMPLE_RATE / (double)N;
}

double an_centroid(const int16_t *x, size_t n) {
  size_t N;
  double *p = spectrum(x, n, &N), s = 0, w = 0;
  for (size_t i = 1; i < N / 2; i++) s += p[i], w += p[i] * (double)i;
  free(p);
  return s < 1e-9 ? 0 : w / s * SB_SAMPLE_RATE / (double)N;
}

double an_alias(const int16_t *x, size_t n) {
  size_t N;
  double *p = spectrum(x, n, &N), f0 = strongest_bin(p, N / 2), total = 0, other = 0;
  for (size_t i = 4; i < N / 2; i++) {
    double h = f0 > 0 ? fabs((double)i - f0 * round((double)i / f0)) : 0;
    total += p[i];
    if (h > 6 || (double)i < f0 / 2) other += p[i];
  }
  free(p);
  return total > 0 ? 10 * log10(other / total + 1e-15) : 0;
}
