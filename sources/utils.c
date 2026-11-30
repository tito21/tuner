#include <stdio.h>

#include "utils.h"

Workplace *workplace_init(size_t num)
{
    Workplace *workplace = malloc(sizeof(*workplace));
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

