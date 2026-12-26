#include <immintrin.h>

/* AVX2 is no part of the baseline, and the function does not ask for it. */
int doubled(void) {
    __m256i v;
    v = _mm256_add_epi32(v, v);
    return 0;
}
