#pragma once

#include <stdlib.h>
#include <math.h>

#include "utils.h"

#define A4_HZ 440.f

char *noteNames[120];

size_t argmax(float *buff, size_t numSamples);
size_t argmin(float *buff, size_t numSamples);
size_t argrelmin(float *buff, float alpha, size_t numSamples);


float parabolicInterpolation(float *y, size_t centerIndex);

#define CENT(F1, F2) 1200.f * log2f(F2 / F1)
#define FREQ(sr, tau) (float)sr / (float)tau

float closestNote(float freq);
const char *noteName(float freq);


void autoCorreleation(float *buff, float *out, size_t numSamples);
void differenceFunction(float *buff, float *out, size_t numSamples);
void CMNdfferenceFunction(float *buff, float *out, size_t numSamples);

float YINPitchDetection(float *buff, size_t numSamples, unsigned int sampleRate, Workplace *workplace);
float autoCorrelationPitchDetection(float *buff, size_t numSamples, unsigned int sampleRate, Workplace *workplace);

float YINPitchDetectionSinglePass(float *buff, size_t numSamples, unsigned int sampleRate, Workplace *workplace);
