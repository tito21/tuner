#include <stddef.h>


typedef struct _FloatComplex
{
    float real;
    float imag;
} FloatComplex;


void float2complex(float *x, FloatComplex *out, size_t n);

void fftImplace(FloatComplex *arr, size_t n);