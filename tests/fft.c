#include <time.h>
#include <stdio.h>
#include <string.h>

#include "../sources/utils.h"
#include "../sources/fft.h"

#define SIZE 4
#define SIZE_BIG 4096

int main()
{

    FloatComplex cosArr[SIZE];
    for (size_t i = 0; i < SIZE; i++)
    {
        cosArr[i].real = (i & 0x1);
        cosArr[i].imag = 0.0f;
    }

    printf("Input Array\n");
    for (size_t i = 0; i < SIZE; i++)
    {
        printf("%d: %f +  %fj\n", i, cosArr[i].real, cosArr[i].imag);
    }

    fftImplace(cosArr, SIZE);

    printf("FFT\n");
    for (size_t i = 0; i < SIZE; i++)
    {
        printf("%d: %f +  %fj\n", i, cosArr[i].real, cosArr[i].imag);
    }

    printf("Big array profile (N=%d)\n", SIZE_BIG);
    FloatComplex arr[SIZE_BIG];
    memset(arr, 0, sizeof(arr));

    uint64_t start = currentTime();
    fftImplace(arr, SIZE_BIG);
    uint64_t end = currentTime();
    printf("Time ellapesed %llu ns\n", end - start);
    printf("Time ellapesed %f s\n", (double) (end - start) / (double) 1000000000ull);

}