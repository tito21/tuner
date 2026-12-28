#include <stdio.h>
#include <time.h>
#include <string.h>

#include "utils.h"


Workplace *workplace_init(size_t num)
{
    Workplace *workplace = malloc(sizeof(Workplace));
    float *out0 = calloc(num, sizeof(float));
    float *out1 = calloc(num, sizeof(float));
    float *out2 = calloc(num, sizeof(float));
    if (out0 == NULL || out1 == NULL || out2 == NULL || workplace == NULL)
    {
        perror("Error initializing the workplace buffer");
        free(out0);
        free(out1);
        free(out2);
        free(workplace);
        return NULL;
    }

    workplace->buff0 = out0;
    workplace->buff1 = out1;
    workplace->buff2 = out2;
    return workplace;
}


void workplace_uninit(Workplace *workplace)
{
    free(workplace->buff0);
    free(workplace->buff1);
    free(workplace->buff2);
    free(workplace);
}

WorkplaceComplex *workplaceComplex_init(size_t num)
{
    WorkplaceComplex *workplace = malloc(sizeof(WorkplaceComplex));
    FloatComplex *out0 = calloc(num, sizeof(FloatComplex));
    float *out1 = calloc(num, sizeof(float));
    if (out0 == NULL || out1 == NULL || workplace == NULL)
    {
        perror("Error initializing the workplace buffer");
        free(out0);
        free(out1);
        free(workplace);
        return NULL;
    }

    workplace->buff0 = out0;
    workplace->buff1 = out1;
    return workplace;
}

void workplaceComplex_uninit(WorkplaceComplex *workplace)
{
    free(workplace->buff0);
    free(workplace->buff1);
    free(workplace);
}

uint64_t currentTime()
{
    struct timespec ts;
    timespec_get(&ts, TIME_UTC);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}


void queueInit(Queue *q)
{
    memset(q, 0, sizeof(*q));
    pthread_mutex_init(&q->mutex, NULL);
    pthread_cond_init(&q->notEmpty, NULL);
    pthread_cond_init(&q->notFull, NULL);
}


void queueUninit(Queue *q)
{
    pthread_mutex_destroy(&q->mutex);
    pthread_cond_destroy(&q->notEmpty);
    pthread_cond_destroy(&q->notFull);
}


bool queueGet(Queue *q, Block *block, bool running)
{
    bool status = false;

    struct timespec timeout;

    clock_gettime(CLOCK_REALTIME, &timeout);
    timeout.tv_nsec += 50 * 1000000;
    if (timeout.tv_nsec >= 1000000000) {
        timeout.tv_sec++;
        timeout.tv_nsec -= 1000000000;
    }

    pthread_mutex_lock(&q->mutex);

    while (q->numElements == 0 && running) {
        if (pthread_cond_timedwait(&q->notEmpty, &q->mutex, &timeout) != 0) {
            break;
        }
    }

    if (q->numElements > 0)
    {
        *block = q->slots[q->head];
        q->head = (q->head + 1) % QUEUE_CAPACITY;
        q->numElements--;

        status = true;

        pthread_cond_signal(&q->notFull);

    }
    pthread_mutex_unlock(&q->mutex);

    return status;
}


bool queuePush(Queue *q, Block *block)
{
    pthread_mutex_lock(&q->mutex);
    if (q->numElements == QUEUE_CAPACITY)
    {
        // Drop the oldest unread block so latency cannot accumulate
        q->head = (q->head + 1) % QUEUE_CAPACITY;
        q->numElements--;
    }
    q->slots[q->tail] = *block;

    q->tail = (q->tail + 1) % QUEUE_CAPACITY;
    q->numElements++;

    pthread_cond_signal(&q->notEmpty);
    pthread_mutex_unlock(&q->mutex);

    return true;
}

