/* SSE2 as C libraries use it. */
#include <emmintrin.h>

#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)

int sse2_integers(void) {
    int out[4];
    __m128i a = _mm_set_epi32(4, 3, 2, 1), b = _mm_set1_epi32(10);
    _mm_storeu_si128((__m128i *)out, _mm_add_epi32(a, b));
    CHECK(out[0] == 11 && out[3] == 14);
    _mm_storeu_si128((__m128i *)out, _mm_shuffle_epi32(a, _MM_SHUFFLE(0, 1, 2, 3)));
    CHECK(out[0] == 4 && out[3] == 1);
    CHECK(_mm_cvtsi128_si32(_mm_srli_si128(a, 8)) == 3 && _mm_extract_epi16(a, 2) == 2);
    CHECK(_mm_movemask_epi8(_mm_cmpgt_epi32(a, _mm_set1_epi32(2))) == 0xff00);
    __m128i bytes = _mm_adds_epu8(_mm_set1_epi8((char)200), _mm_set1_epi8(100));
    CHECK((_mm_cvtsi128_si32(bytes) & 0xff) == 255);
    CHECK(_mm_cvtsi128_si64(_mm_mul_epu32(b, b)) == 100);
    return 0;
}

int sse2_floats(void) {
    float f[4];
    double d[2];
    _mm_storeu_ps(f, _mm_mul_ps(_mm_setr_ps(1, 2, 3, 4), _mm_set1_ps(0.5f)));
    CHECK(f[0] == 0.5f && f[3] == 2);
    _mm_storeu_pd(d, _mm_sqrt_pd(_mm_set_pd(16, 9)));
    CHECK(d[0] == 3 && d[1] == 4);
    CHECK(_mm_movemask_pd(_mm_cmplt_pd(_mm_setzero_pd(), _mm_set_pd(-1, 1))) == 1);
    CHECK(_mm_cvttsd_si32(_mm_set_sd(-2.9)) == -2 && _mm_cvtsd_f64(_mm_cvtsi32_sd(_mm_setzero_pd(), 7)) == 7);
    return 0;
}

/* The position of a byte, 16 at a time: the comma is the 17th. */
int sse2_search(void) {
    static const char text[] = "0123456789abcdef,0123456789abcdef";
    __m128i want = _mm_set1_epi8(',');
    for (int at = 0; at < 16; at++) {
        int mask = _mm_movemask_epi8(_mm_cmpeq_epi8(_mm_loadu_si128((const __m128i *)(text + at)), want));
        if (mask) { CHECK(at + __builtin_ctz(mask) == 16); return 0; }
    }
    return __LINE__;
}
