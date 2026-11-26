#include <stdio.h>
#include <windows.h>

#ifndef LOOP_N
#define LOOP_N 34000000
#endif

__attribute__((sysv_abi)) int test(int n);

int main() {
    LARGE_INTEGER freq, t1, t2;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&t1);
    int r = 0;
    int i = LOOP_N;
    while (i--) {
        r += test(1);
    }
    QueryPerformanceCounter(&t2);
    double ms = (double)(t2.QuadPart - t1.QuadPart) * 1000.0 / freq.QuadPart;
    printf("Result: %d %.6f\n", r, ms);
    return 0;
}