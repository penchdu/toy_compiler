#define _GNU_SOURCE 1
#include <stdio.h>
#include <time.h>

__attribute__((sysv_abi)) int test(int n);

int main() {
    volatile int n = 100;
    struct timespec t1, t2;
    clock_gettime(CLOCK_MONOTONIC_RAW, &t1);
    volatile int r = test(n);
    clock_gettime(CLOCK_MONOTONIC_RAW, &t2);
    double ms = (double)(t2.tv_sec - t1.tv_sec) * 1000.0
              + (double)(t2.tv_nsec - t1.tv_nsec) / 1000000.0;
    printf("Result: %d %.6f\n", r, ms);
    return 0;
}