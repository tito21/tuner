#include <stdio.h>
#include <math.h>
#include <string.h>

#include "raymath.h"

#include "pitchDetection.h"

// static char *noteNames[] = {
//     "C0", "C#0", "D0", "D#0", "E0", "F0", "F#0", "G0", "G#0", "A0", "A#0", "B0",
//     "C1", "C#1", "D1", "D#1", "E1", "F1", "F#1", "G1", "G#1", "A1", "A#1", "B1",
//     "C2", "C#2", "D2", "D#2", "E2", "F2", "F#2", "G2", "G#2", "A2", "A#2", "B2",
//     "C3", "C#3", "D3", "D#3", "E3", "F3", "F#3", "G3", "G#3", "A3", "A#3", "B3",
//     "C4", "C#4", "D4", "D#4", "E4", "F4", "F#4", "G4", "G#4", "A4"
//     };

char *noteNames[] = {
    "C0",
    "C#0",
    "D0",
    "D#0",
    "E0",
    "F0",
    "F#0",
    "G0",
    "G#0",
    "A0",
    "A#0",
    "B0",
    "C1",
    "C#1",
    "D1",
    "D#1",
    "E1",
    "F1",
    "F#1",
    "G1",
    "G#1",
    "A1",
    "A#1",
    "B1",
    "C2",
    "C#2",
    "D2",
    "D#2",
    "E2",
    "F2",
    "F#2",
    "G2",
    "G#2",
    "A2",
    "A#2",
    "B2",
    "C3",
    "C#3",
    "D3",
    "D#3",
    "E3",
    "F3",
    "F#3",
    "G3",
    "G#3",
    "A3",
    "A#3",
    "B3",
    "C4",
    "C#4",
    "D4",
    "D#4",
    "E4",
    "F4",
    "F#4",
    "G4",
    "G#4",
    "A4",
    "A#4",
    "B4",
    "C5",
    "C#5",
    "D5",
    "D#5",
    "E5",
    "F5",
    "F#5",
    "G5",
    "G#5",
    "A5",
    "A#5",
    "B5",
    "C6",
    "C#6",
    "D6",
    "D#6",
    "E6",
    "F6",
    "F#6",
    "G6",
    "G#6",
    "A6",
    "A#6",
    "B6",
    "C7",
    "C#7",
    "D7",
    "D#7",
    "E7",
    "F7",
    "F#7",
    "G7",
    "G#7",
    "A7",
    "A#7",
    "B7",
    "C8",
    "C#8",
    "D8",
    "D#8",
    "E8",
    "F8",
    "F#8",
    "G8",
    "G#8",
    "A8",
    "A#8",
    "B8",
    "C9",
    "C#9",
    "D9",
    "D#9",
    "E9",
    "F9",
    "F#9",
    "G9",
    "G#9",
    "A9",
    "A#9",
    "B9",
};

float closestNote(float freq)
{
    float n = 12.f * log2f(freq / A4_HZ) + 57;
    int n_target = roundf(n);
    n_target = (n_target > 110) ? 109 : ((n_target < 0) ? 0 : n_target);
    float target_freq = powf(2.f, (n_target - 57.f) / 12.f) * A4_HZ;

    return target_freq;
}

const char *noteName(float freq)
{
    float n = 12.f * log2f(freq / A4_HZ) + 57;
    int n_target = roundf(n);
    n_target = (n_target > 110) ? 109 : ((n_target < 0) ? 0 : n_target);
    return noteNames[n_target];

}
void autoCorreleation(float *buff, float *out, size_t numSamples)
{
    for (size_t tau = 0; tau < numSamples; tau++)
    {
        out[tau] = 0;
        for (size_t j = 0; j < numSamples - tau; j++)
        {
            out[tau] += buff[j] * buff[j + tau];
        }
    }
}

void differenceFunction(float *buff, float *out, size_t numSamples)
{
    size_t halfN = numSamples / 2;
    for (size_t tau = 0; tau < halfN; tau++)
    {
        float sum_df = 0.0f;
        for (size_t j = 0; j < halfN; j++)
        {
            float diff = buff[j] - buff[j + tau];
            sum_df += diff * diff;
        }
        out[tau] = sum_df;
    }
    for (size_t tau = halfN; tau < numSamples; tau++)
    {
        out[tau] = 0.0f;
    }
}


void CMNdifferenceFunction(float *df, float *out, size_t numSamples)
{
    float sum = df[0];
    out[0] = 1.0;
    for (size_t tau = 1; tau < numSamples; tau++)
    {
        sum += df[tau];
        float avg = sum / tau;
        // out[tau] = df[tau] / avg;
        out[tau] = (avg == 0.0f) ? 1.0f : df[tau] / avg;
    }
}


float parabolicInterpolation(float *y, size_t centerIndex)
{
    // float x0 = centerIndex - 1;
    // float x1 = centerIndex;
    // float x2 = centerIndex + 1;

    float x = centerIndex;

    float y0 = y[centerIndex - 1];
    float y1 = y[centerIndex];
    float y2 = y[centerIndex + 1];

    // float a = 1 / 2 * y0 - y1 + 1 / 2 * y2;
    // float b = -1 / 2 * (2 * x + 1) * y0 + x * (2 * y1 - y2) + 1 / 2 * y2;
    // float c = -1 / 2 * x * x * (2 * y1 - y2) + 1 / 2 * (x * x + x) * y0 - 1 / 2 * x * y2 + y1;

    // float x02 = x0 * x0;
    // float x12 = x1 * x1;
    // float x22 = x2 * x2;

    // float a = ((x1 - x2)*y0 - x0*(y1 - y2) + x2*y1 - x1*y2)/(x02*(x1 - x2) + x12*x2 - x1*x22 - (x12 - x22)*x0);
    // float b = (x02*(y1 - y2) - x22*y1 + x12*y2 - (x12 - x22)*y0)/(x02*(x1 - x2) + x12*x2 - x1*x22 - (x12 - x22)*x0);
    // float c = -((x2*y1 - x1*y2)*x02 - (x22*y1 - x12*y2)*x0 - (x12*x2 - x1*x22)*y0)/(x02*(x1 - x2) + x12*x2 - x1*x22 - (x12 - x22)*x0);

    // float x_min = - b / (2 * a);

    return x + (y0 - y2) / (2 * (y0 - 2 * y1 + y2));
}

inline size_t argmax(float *buff, size_t numSamples)
{
    float max = -INFINITY;
    size_t i_max = -1;
    for (size_t i = 0; i < numSamples; i++)
    {
        if (buff[i] > max)
        {
            max = buff[i];
            i_max = i;
        }
    }
    return i_max;
}

inline size_t argmin(float *buff, size_t numSamples)
{
    float min = INFINITY;
    size_t i_min = numSamples - 1;
    for (size_t i = 0; i < numSamples; i++)
    {
        if (buff[i] < min)
        {
            min = buff[i];
            i_min = i;
        }
    }
    return i_min;
}


inline size_t argrelmin(float *buff, float alpha, size_t numSamples)
{

    float min = INFINITY;
    size_t i_min = numSamples - 1;
    for (size_t i = 1; i < numSamples - 1; i++)
    {
        if ((buff[i] < buff[i + 1]) && (buff[i] < buff[i - 1]) && (buff[i] < alpha))
        {
            return i;
        }
        if (buff[i] < min)
        {
            min = buff[i];
            i_min = i;
        }
    }
    printf("No value bellow alpha found\n");
    return i_min;
}


float autoCorrelationPitchDetection(float *buff, size_t numSamples, unsigned int sampleRate, Workplace *workplace)
{
    autoCorreleation(buff, workplace->buff1, numSamples);
    // Offeset the buffer to not select the first lag that correspond to the total power
    size_t i_max = argmax(workplace->buff1 + 1, numSamples - 1) + 1;
    float freq = FREQ(sampleRate, i_max);
    return freq;
}


float YINPitchDetection(float *buff, size_t numSamples, unsigned int sampleRate, Workplace *workplace)
{
    // TODO: Use the fft to calculate the differences see:
    // - https://github.com/JorenSix/TarsosDSP/blob/master/core/src/main/java/be/tarsos/dsp/pitch/FastYin.java
    // - https://github.com/aubio/aubio/blob/master/src/pitch/pitchyinfast.c
    size_t halfN = numSamples / 2;
    differenceFunction(buff, workplace->buff1, numSamples);
    CMNdifferenceFunction(workplace->buff1, workplace->buff2, halfN);
    // size_t i_min = argmin(workplace->buff1, halfN);
    size_t i_min = argrelmin(workplace->buff2, 0.1, halfN);
    i_min = Clamp(i_min, 1, halfN - 2);
    float lagMin = parabolicInterpolation(workplace->buff1, i_min);
    float freq = FREQ(sampleRate, lagMin);

    return freq;
}


float YINPitchDetectionSinglePass(float *buff, size_t numSamples, unsigned int sampleRate, Workplace *workplace)
{
    float *df = workplace->buff1;
    float *cmndf = workplace->buff2;

    float alpha = 0.1f;
    size_t maxTau = numSamples / 2;

    float sum = 0.0f;
    df[0] = 0.0f;
    cmndf[0] = 1.0f;
    float min = INFINITY;
    size_t i_min = 1;
    for (size_t tau = 1; tau < maxTau; tau++)
    {
        // Difference function (standard YIN half-window, no zero-padding)
        float sum_df = 0.0f;
        for (size_t j = 0; j < maxTau; j++)
        {
            float diff = buff[j] - buff[j + tau];
            sum_df += diff * diff;
        }
        df[tau] = sum_df;

        // Cumulative mean normalized difference function
        sum += sum_df;
        float avg = sum / (float)tau;
        cmndf[tau] = (avg == 0.0f) ? 1.0f : sum_df / avg;

        // Save the minimum if no value is less than alpha
        if (cmndf[tau] < min)
        {
            min = cmndf[tau];
            i_min = tau;
        }

        // Test if the previous point was a local minimum
        if (tau > 2)
        {
            if ((cmndf[tau - 1] < cmndf[tau]) && (cmndf[tau - 1] < cmndf[tau - 2]) && (cmndf[tau - 1] < alpha))
            {
                float lagMin = parabolicInterpolation(df, tau - 1);
                // printf("Early df %f %f %f, tau %zu, lag interp %f\n", df[tau - 2], df[tau - 1], df[tau], tau - 1, lagMin);
                float freq = FREQ(sampleRate, lagMin);
                return freq;
            }
        }
    }

    printf("No value bellow alpha found\n");
    if (i_min < 1) i_min = 1;
    if (i_min > maxTau - 2) i_min = maxTau - 2;
    float lagMin = parabolicInterpolation(df, i_min);
    // printf("New df %f %f %f, tau %zu, lag interp %f\n", df[i_min - 1], df[i_min], df[i_min + 1], i_min, lagMin);
    float freq = FREQ(sampleRate, lagMin);
    return freq;

}
