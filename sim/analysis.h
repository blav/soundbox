#pragma once
#include <stddef.h>
#include <stdint.h>

double an_peak(const int16_t *x, size_t n);
double an_rms(const int16_t *x, size_t n);
double an_dc(const int16_t *x, size_t n);
double an_step(const int16_t *x, size_t n);     // largest jump between two samples
double an_freq(const int16_t *x, size_t n);     // strongest component, Hz
double an_centroid(const int16_t *x, size_t n); // brightness, Hz
double an_alias(const int16_t *x, size_t n);    // non-harmonic energy / total, dB
