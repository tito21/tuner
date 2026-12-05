#pragma once

#include <stdlib.h>
#include <math.h>

#include "raylib.h"

#define SAMPLE_RATE 44100 // Hz
#define HARMONICS 5
#define HARMONICS_DECAY 0.1 // constant to decay the Harmonics
#define F0 100.0f // Hz
#define A 1


float randn()
{
    float u1 = GetRandomValue(0, RAND_MAX) / (float)RAND_MAX;
    float u2 = GetRandomValue(0, RAND_MAX) / (float)RAND_MAX;

    float c = cosf(2 * M_PI * u2);
    float l = sqrtf(-2 * logf(u1));
    // printf("u1 %f, u2 %f, c %f, l %f\n", u1, u2, c, l);
    return l * c;
}


void sampleSignal(float *buff, float n, size_t numSamples)
{
    for (int i = 0; i < numSamples; i++)
    {
        float s = 0;
        float t = (float)i / (float)SAMPLE_RATE;
        for (int h = 1; h < HARMONICS + 1; h++)
        {
            float x = h - 1;
            // float a = - (x + HARMONICS) * (x - HARMONICS) / (HARMONICS * HARMONICS);
            float a = - expf(-HARMONICS_DECAY * x);
            float f = h * F0;
            // s += A * a * sinf(M_2_PI * f * t);
            s += a * sinf(2 * M_PI * f * t) + n * randn();
        }
        buff[i] = s;
    }
}
