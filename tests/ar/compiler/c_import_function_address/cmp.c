/* Compiled by its own import: cmp_int has external linkage and a C ABI
   signature, so it has a C entry, the one address of the function. */
int cmp_int(const void *a, const void *b) {
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}
int twice(int x) { return 2 * x; }
void *cmp_self(void) { return (void *)cmp_int; }
