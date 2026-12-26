#include <stdarg.h>
#include "sum.h"

int total(int count, ...) {
    va_list rest;
    int sum = 0;
    va_start(rest, count);
    for (int i = 0; i < count; i++) sum += va_arg(rest, int);
    va_end(rest);
    return sum;
}

double mean(int count, ...) {
    va_list rest;
    double sum = 0;
    if (count == 0) return -1;
    va_start(rest, count);
    for (int i = 0; i < count; i++) sum += va_arg(rest, double);
    va_end(rest);
    return sum / count;
}

int twice(int x) { return 2 * x; }
