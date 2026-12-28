#pragma once

#include <stdlib.h>
#include <stdbool.h>

#include <pthread.h>

#include "fft.h"

#ifndef QUEUE_CAPACITY
#define QUEUE_CAPACITY 1
#endif

#ifndef FRAME_COUNT
#define FRAME_COUNT 4096
#endif

// #define MAP(in, in_min, in_max, out_min, out_max) (in - in_min) / (in_max - in_min) * (out_max - out_min) + out_min
// #define CLAMP(in, in_min, in_max) (in < in_min) ? in_min : (in > in_max) ? in_max : in;

typedef struct _Workplace {
    float *buff0; // The first buffer is used to store the output of the filtered input
    float *buff1;
    float *buff2;
} Workplace;

Workplace *workplace_init(size_t num);
void workplace_uninit(Workplace *workplace);


typedef struct _WorkplaceComplex {
    FloatComplex *buff0;
    float *buff1; // The second buffer is the spectrum
} WorkplaceComplex;

WorkplaceComplex *workplaceComplex_init(size_t num);
void workplaceComplex_uninit(WorkplaceComplex *workplace);

uint64_t currentTime();


typedef struct _Block {
    float data[FRAME_COUNT];
    size_t count;
    uint64_t timestamp;
} Block;


typedef struct _Queue {
    Block slots[QUEUE_CAPACITY];
    size_t head;
    size_t tail;
    size_t numElements;

    pthread_mutex_t mutex;
    pthread_cond_t notEmpty;
    pthread_cond_t notFull;
} Queue;


void queueInit(Queue *q);
void queueUninit(Queue *q);
bool queueGet(Queue *q, Block *block, bool running);
bool queuePush(Queue *q, Block *block);

