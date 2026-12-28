#include <math.h>

#include "fft.h"


void float2complex(float *x, FloatComplex *out, size_t n)
{
    for (size_t i = 0; i < n; i++)
    {
        out[i].real = x[i];
        out[i].imag = 0.0f;
    }

}

// From Wikipedia & raylib example
// https://en.wikipedia.org/wiki/Cooley%E2%80%93Tukey_FFT_algorithm#Data_reordering,_bit_reversal,_and_in-place_algorithms
// https://www.raylib.com/examples/audio/loader.html?name=audio_spectrum_visualizer
// n must be a power of 2
void fftImplace(FloatComplex *arr, size_t n)
{
    // Bit reverse
    int j = 0;
    for (int i = 1; i < n - 1; i++)
    {
        int bit = n >> 1;
        while (j >= bit)
        {
            j -= bit;
            bit >>= 1;
        }
        j += bit;
        if (i < j)
        {
            FloatComplex temp = arr[i];
            arr[i] = arr[j];
            arr[j] = temp;
        }
    }

    for (size_t m = 2; m <= n; m <<= 1)
    {
        float angle = -2.0f * M_2_PI / (float)m;
        FloatComplex twiddleUnit = { .real = cosf(angle), .imag = sinf(angle)};
        for (size_t k = 0; k < n; k += m)
        {
            FloatComplex twiddleCurrent = { .real = 1.0f, .imag = 0.0f };
            for (size_t j = 0; j < m / 2; j++)
            {
                FloatComplex even = arr[k + j];
                FloatComplex odd = arr[k + j + m/2];
                // xy = (a+ib)(c+id)
                //    = ac+ibc+iad-bd
                //    = (ac-bd)+i(ad+bc)

                // t = twiddleCurrent * odd
                FloatComplex t = {
                    .real = twiddleCurrent.real * odd.real - twiddleCurrent.imag * odd.imag,
                    .imag = twiddleCurrent.real * odd.imag + twiddleCurrent.imag * odd.real
                };

                // even + t
                arr[k + j].real = even.real + t.real;
                arr[k + j].imag = even.imag + t.imag;

                // even - t
                arr[k + j + m/2].real = even.real - t.real;
                arr[k + j + m/2].imag = even.imag - t.imag;

                // twiddleUnit * twiddleCurrent
                twiddleCurrent.real = twiddleUnit.real * twiddleCurrent.real - twiddleUnit.imag * twiddleCurrent.imag;
                twiddleCurrent.imag = twiddleUnit.real * twiddleCurrent.imag + twiddleUnit.imag * twiddleCurrent.real;
            }
        }

    }

}

void spectrumSquare(FloatComplex *in, float *out, size_t n)
{
    for (size_t i = 0; i < n; i++)
    {
        out[i] = in[i].real * in[i].real + in[i].imag * in[i].imag;
    }
}

int numRelMax(float *in, float alpha, size_t n)
{
    int numPeaks = 0;
    for (size_t i = 1; i < n - 1; i++)
    {
        if ((in[i] > in[i + 1]) && (in[i] > in[i - 1]) && (in[i] > alpha))
        {
            numPeaks += 1;
        }
    }
    return numPeaks;
}
