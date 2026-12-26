// The C library of the target, headers and code: text, memory, sorting through
// a callback, numbers, mathematics in long double, errors and files.
#include <errno.h>
#include <float.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int by_value(const void *a, const void *b) {
    return *(const int *)a - *(const int *)b;
}

static int format(char *text, size_t size, const char *shape, ...) {
    va_list rest;
    va_start(rest, shape);
    int count = vsnprintf(text, size, shape, rest);
    va_end(rest);
    return count;
}

static int constructed;
__attribute__((constructor)) static void construct(void) { constructed = 7; }

int check_text(void) {
    char text[96];
    if (constructed != 7) return 1;
    int count = format(text, sizeof text, "%s %05d %x %.3f %c %lld", "sum", 42, 255u, 2.5, 'z', 1234567890123LL);
    if (count != 34 || strcmp(text, "sum 00042 ff 2.500 z 1234567890123") != 0) return 2;
    char *copy = malloc(64);
    if (!copy) return 3;
    strcpy(copy, "abc,def");
    copy = realloc(copy, 4096);
    if (!copy || strcmp(strtok(copy, ","), "abc") != 0 || strcmp(strtok(NULL, ","), "def") != 0) return 4;
    free(copy);
    return 0;
}

int check_numbers(void) {
    int values[6] = { 5, 1, 4, 2, 3, 0 };
    qsort(values, 6, sizeof values[0], by_value);
    for (int i = 0; i < 6; i++) if (values[i] != i) return 5;
    int key = 4;
    if (bsearch(&key, values, 6, sizeof key, by_value) != &values[4]) return 6;
    if (strtol("-7f", NULL, 16) != -127 || strtod("0.125", NULL) != 0.125) return 7;
    errno = 0;
    strtol("99999999999999999999999", NULL, 10);
    if (errno != ERANGE) return 8;
    if (sqrt(2.25) != 1.5 || floor(-1.5) != -2.0 || pow(2, 10) != 1024) return 9;
    long double third = 1.0L / 3.0L;
    if (fabsl(third * 3.0L - 1.0L) > LDBL_EPSILON || sqrtl(6.25L) != 2.5L) return 10;
    return 0;
}

int check_file(void) {
    const char *name = "c_library_calls.tmp";
    FILE *file = fopen(name, "wb");
    if (!file) return 11;
    if (fprintf(file, "%d %s\n", 17, "line") != 8 || fclose(file) != 0) return 12;
    file = fopen(name, "rb");
    if (!file) return 13;
    int number = 0;
    char word[8];
    if (fscanf(file, "%d %7s", &number, word) != 2 || number != 17 || strcmp(word, "line") != 0) return 14;
    if (fseek(file, 0, SEEK_END) != 0 || ftell(file) != 8) return 15;
    fclose(file);
    if (remove(name) != 0) return 16;
    return 0;
}
