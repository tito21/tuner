#pragma once

#include <stdlib.h>
#include <stdbool.h>

typedef struct _CircBuffer
{
    float *buff;
    size_t head; // Reading start position
    size_t tail; // Writing start position
    size_t capacity; // Total buffer capacity
    bool full; // is the buffer at capacity
} CircBuffer;

void CircBufferPush(CircBuffer *buffer, float elem);
size_t CircBufferSize(const CircBuffer *buffer);
float CircBufferGetElement(const CircBuffer *buffer, size_t i);
