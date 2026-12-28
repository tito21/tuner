#pragma once

#include <stddef.h>

typedef struct _FloatComplex
{
    float real;
    float imag;
} FloatComplex;


void float2complex(float *x, FloatComplex *out, size_t n);

void fftImplace(FloatComplex *arr, size_t n);

void spectrumSquare(FloatComplex *in, float *out, size_t n);
int numRelMax(float *in, float alpha, size_t n);