#include "circBuffer.h"


void CircBufferPush(CircBuffer *buffer, float elem)
{
    buffer->tail = (buffer->tail + 1) % buffer->capacity;

    if (buffer->tail == buffer->head)
    {
        buffer->head = (buffer->head + 1) % buffer->capacity;
        buffer->full = true;
    }
    // *(buffer->buff + buffer->tail) = *elem;
    buffer->buff[buffer->tail] = elem;
}

size_t CircBufferSize(const CircBuffer *buffer)
{
    return buffer->full ? buffer->capacity : buffer->tail - buffer->head;
}

float CircBufferGetElement(const CircBuffer *buffer, size_t i)
{
    size_t size = CircBufferSize(buffer);
    size_t currentPos = (i + buffer->head) % size;
    return buffer->buff[currentPos];
}

