#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

bool write_wav(const char *path, const int16_t *x, size_t n);
bool write_png(const char *path, const uint16_t *rgb565, int w, int h);
// Fraction of bytes that differ visibly between two files from write_png(); negative if unreadable.
double compare_png(const char *path, const char *reference);
