#include <stdlib.h>
/* Defined by cmp.c, another import: their addresses are the C entries
   there. abs is the C library's: its address is its symbol's. */
int cmp_int(const void *a, const void *b);
int twice(int x);
typedef int (*unary)(int);
void *cmp_here(void) { return (void *)cmp_int; }
int sorted_ok(void) {
    int v[5] = {5, 1, 4, 2, 3};
    qsort(v, 5, sizeof v[0], cmp_int);
    for (int i = 0; i < 5; i++) if (v[i] != i + 1) return 0;
    return 1;
}
int apply(unary f, int x) { return f(x); }
int through_pointers(void) { return apply(twice, 5) + apply(abs, -7); }
