#include <time.h>
#include <stdio.h>

#include "external/miniaudio.h"

#include "../sources/pitchDetection.h"
#include "../sources/sampleSignal.h"
#include "../sources/utils.h"

#define Q_FACTOR 0.7071067811865475f

uint64_t currentTime()
{
    struct timespec ts;
    timespec_get(&ts, TIME_UTC);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}


int main()
{
    const size_t numSamples = 4096;
    uint64_t start;
    uint64_t end;

    float signal[numSamples];
    sampleSignal(signal, 0.0, numSamples);
    // for (int i = 0; i < numSamples; i++)
    // {
    //     printf("%f\n", signal[i]);
    // }

    Workplace *workplace = workplace_init(numSamples);

    ma_bpf2 filter;
    ma_bpf2_config config = ma_bpf2_config_init(ma_format_f32, 1, SAMPLE_RATE, F0, Q_FACTOR);
    ma_result result = ma_bpf2_init(&config, NULL, &filter);

    start = currentTime();
    ma_bpf2_process_pcm_frames(&filter, signal, signal, numSamples);
    end = currentTime();
    printf("Filter\n");
    printf("Time ellapesed %llu ns\n", end - start);
    printf("Time ellapesed %f s\n", (double) (end - start) / (double) 1000000000ull);

    printf("Filter a1 %f, a2 %f\n", filter.bq.a1.f32, filter.bq.a2.f32);
    printf("Filter b0 %f, b1 %f, b2 %f\n", filter.bq.b0.f32, filter.bq.b1.f32, filter.bq.b2.f32);

    // for (int i = 0; i < numSamples; i++)
    // {
    //     printf("%f\n", signal[i]);
    // }

    start = currentTime();
    float freq = YINPitchDetection(signal, numSamples, SAMPLE_RATE, workplace);
    end = currentTime();

    printf("Multiple Loops\n");
    printf("Target freq: %f Detected freq: %f\n", F0, freq);
    printf("Time ellapesed %llu ns\n", end - start);
    printf("Time ellapesed %f s\n", (double) (end - start) / (double) 1000000000ull);


    start = currentTime();
    freq = YINPitchDetectionSinglePass(signal, numSamples, SAMPLE_RATE, workplace);
    end = currentTime();

    printf("Single Loop\n");
    printf("Target freq: %f Detected freq: %f\n", F0, freq);
    printf("Time ellapesed %llu ns\n", end - start);
    printf("Time ellapesed %f s\n", (double) (end - start) / (double) 1000000000ull);

    printf("Frame duration: %f s\n", (double) numSamples / (double) SAMPLE_RATE);

    return 0;
}

