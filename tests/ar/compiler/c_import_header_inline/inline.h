/* A header's static and inline functions: compiled with the import, so
   SultanC calls them like the header's other functions. */
#ifndef INLINE_H
#define INLINE_H
#include <stdlib.h>

static inline int twice(int x) { return x * 2; }

static inline int fact(int n) { return n <= 1 ? 1 : n * fact(n - 1); }

/* An inline definition (C99 6.7.4) calling a static one. */
inline int plus_one(int x) { return twice(x) / 2 + 1; }

/* A static local keeps its value between calls. */
static inline int next_id(void) {
    static int n = 40;
    return ++n;
}

/* A call into the C library. */
static inline int abs_diff(int a, int b) { return abs(a - b); }

#endif
