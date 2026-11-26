#include <stdio.h>
#include <windows.h>

__attribute__((sysv_abi)) int test(int n);

int main() {
    volatile int n = 100;
    LARGE_INTEGER freq, t1, t2;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&t1);
    volatile int r = test(n);
    QueryPerformanceCounter(&t2);
    double ms = (double)(t2.QuadPart - t1.QuadPart) * 1000.0 / freq.QuadPart;
    printf("Result: %d %.6f\n", r, ms);
    return 0;
}