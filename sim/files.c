#include "files.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sb_engine.h"

static void le(FILE *f, uint32_t v, int bytes) {
  for (int i = 0; i < bytes; i++) fputc((int)(v >> (8 * i) & 255), f);
}

bool write_wav(const char *path, const int16_t *x, size_t n) {
  FILE *f = fopen(path, "wb");
  if (!f) return false;
  uint32_t bytes = (uint32_t)n * 2;
  fputs("RIFF", f), le(f, 36 + bytes, 4), fputs("WAVEfmt ", f);
  le(f, 16, 4), le(f, 1, 2), le(f, 1, 2), le(f, SB_SAMPLE_RATE, 4), le(f, SB_SAMPLE_RATE * 2, 4), le(f, 2, 2), le(f, 16, 2);
  fputs("data", f), le(f, bytes, 4);
  for (size_t i = 0; i < n; i++) le(f, (uint16_t)x[i], 2);
  return fclose(f) == 0;
}

static uint8_t *be(uint8_t *p, uint32_t v) {
  for (int i = 3; i >= 0; i--) *p++ = (uint8_t)(v >> (8 * i));
  return p;
}

static bool chunk(FILE *f, const char *type, const uint8_t *data, size_t n) {
  uint8_t word[4];
  uint32_t crc = ~0u;
  for (size_t i = 0; i < n + 4; i++) {
    crc ^= i < 4 ? (uint8_t)type[i] : data[i - 4];
    for (int k = 0; k < 8; k++) crc = crc >> 1 ^ (0xedb88320u & -(crc & 1));
  }
  be(word, (uint32_t)n), fwrite(word, 1, 4, f);
  fwrite(type, 1, 4, f), fwrite(data, 1, n, f);
  be(word, ~crc);
  return fwrite(word, 1, 4, f) == 4;
}

// Uncompressed PNG: no zlib dependency, and two images of the same size compare byte by byte.
bool write_png(const char *path, const uint16_t *px, int w, int h) {
  size_t line = 1 + 3 * (size_t)w, n = line * (size_t)h;
  uint8_t *raw = calloc(1, n), *z = malloc(n + n / 65535 * 5 + 16), *p = z;
  FILE *f = fopen(path, "wb");
  if (!raw || !z || !f) abort();
  for (int i = 0; i < w * h; i++) {
    uint8_t *q = raw + line * (size_t)(i / w) + 1 + 3 * (i % w);
    q[0] = (uint8_t)((px[i] >> 11) * 255 / 31), q[1] = (uint8_t)((px[i] >> 5 & 63) * 255 / 63), q[2] = (uint8_t)((px[i] & 31) * 255 / 31);
  }
  *p++ = 0x78, *p++ = 1;
  uint32_t a = 1, b = 0;
  for (size_t i = 0; i < n; i++) a = (a + raw[i]) % 65521, b = (b + a) % 65521;
  for (size_t i = 0; i < n;) {
    size_t k = n - i < 65535 ? n - i : 65535;
    *p++ = i + k == n;
    *p++ = (uint8_t)k, *p++ = (uint8_t)(k >> 8), *p++ = (uint8_t)~k, *p++ = (uint8_t)(~k >> 8);
    memcpy(p, raw + i, k), p += k, i += k;
  }
  p = be(p, b << 16 | a);
  uint8_t head[13] = {0};
  be(head, (uint32_t)w), be(head + 4, (uint32_t)h), head[8] = 8, head[9] = 2;
  fwrite("\x89PNG\r\n\x1a\n", 1, 8, f);
  bool ok = chunk(f, "IHDR", head, 13) && chunk(f, "IDAT", z, (size_t)(p - z)) && chunk(f, "IEND", head, 0);
  free(raw), free(z);
  return fclose(f) == 0 && ok;
}

double compare_png(const char *path, const char *reference) {
  FILE *f = fopen(path, "rb"), *g = fopen(reference, "rb");
  double result = -1;
  if (f && g) {
    long n = 0, bad = 0;
    for (int a, b; a = fgetc(f), b = fgetc(g), a != EOF || b != EOF; n++) bad += a == EOF || b == EOF || abs(a - b) > 24;
    result = n ? (double)bad / (double)n : -1;
  }
  if (f) fclose(f);
  if (g) fclose(g);
  return result;
}
