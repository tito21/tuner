#pragma once

#include <stdlib.h>

// #define MAP(in, in_min, in_max, out_min, out_max) (in - in_min) / (in_max - in_min) * (out_max - out_min) + out_min
// #define CLAMP(in, in_min, in_max) (in < in_min) ? in_min : (in > in_max) ? in_max : in;

typedef struct _Workplace {
    float *buff0; // The first buffer is used to store the output of the filtered input
    float *buff1;
    float *buff2;
} Workplace;

Workplace *workplace_init(size_t num);
void workplace_uninit(Workplace *workplace);
