#define _GNU_SOURCE 1
#include <stdio.h>
#include <time.h>

#ifndef LOOP_N
#define LOOP_N 34000000
#endif

__attribute__((sysv_abi)) int test(int n);

int main() {
    struct timespec t1, t2;
    clock_gettime(CLOCK_MONOTONIC_RAW, &t1);
    int r = 0;
    int i = LOOP_N;
    while (i--) {
        r += test(1);
    }
    clock_gettime(CLOCK_MONOTONIC_RAW, &t2);
    double ms = (double)(t2.tv_sec - t1.tv_sec) * 1000.0
              + (double)(t2.tv_nsec - t1.tv_nsec) / 1000000.0;
    printf("Result: %d %.6f\n", r, ms);
    return 0;
}