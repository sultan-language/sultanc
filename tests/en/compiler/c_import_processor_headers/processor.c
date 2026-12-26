/* The processors' own headers: x86-64's <immintrin.h>, AArch64's
   <arm_neon.h> and <arm_acle.h>. Each function returns 0, or the line that
   failed. */
#include <stdint.h>
#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)

#if defined(__x86_64__)
#include <immintrin.h>

int processor_integers(void) {
    int32_t out[4];
    __m128i a = _mm_setr_epi32(1, 2, 3, 4), b = _mm_set1_epi32(10);
    _mm_storeu_si128((__m128i *)out, _mm_add_epi32(a, b));
    CHECK(out[0] == 11 && out[3] == 14);
    CHECK(_mm_cvtsi128_si32(_mm_shuffle_epi32(a, _MM_SHUFFLE(0, 1, 2, 3))) == 4);
    CHECK(_mm_movemask_epi8(_mm_cmpeq_epi32(a, _mm_setr_epi32(1, 0, 3, 0))) == 0x0F0F);
    __m128i bytes = _mm_setr_epi8(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
    CHECK(_mm_extract_epi16(_mm_unpacklo_epi8(bytes, _mm_setzero_si128()), 3) == 3);
    return 0;
}

int processor_floats(void) {
    float out[4];
    _mm_storeu_ps(out, _mm_sqrt_ps(_mm_setr_ps(1, 4, 9, 16)));
    CHECK(out[0] == 1 && out[1] == 2 && out[2] == 3 && out[3] == 4);
    __m128d d = _mm_mul_pd(_mm_set_pd(3, 2), _mm_set1_pd(2));
    CHECK(_mm_cvtsd_f64(d) == 4 && _mm_cvtsd_f64(_mm_unpackhi_pd(d, d)) == 6);
    return 0;
}

__attribute__((target("avx2"))) static int wide_sum(void) {
    __m256i v = _mm256_add_epi32(_mm256_set1_epi32(3), _mm256_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7));
    int32_t out[8];
    int i, sum = 0;
    _mm256_storeu_si256((__m256i *)out, v);
    for (i = 0; i < 8; i++) sum += out[i];
    return sum;
}

int processor_wide(void) {
    if (__builtin_cpu_supports("avx2")) CHECK(wide_sum() == 52);
    CHECK(__builtin_popcount(0xF0F0) == 8);
    return 0;
}
#elif defined(__aarch64__)
#include <arm_neon.h>
#include <arm_acle.h>

int processor_integers(void) {
    int32_t in[4] = { 1, 2, 3, 4 }, out[4];
    int32x4_t a = vld1q_s32(in);
    vst1q_s32(out, vaddq_s32(a, vdupq_n_s32(10)));
    CHECK(out[0] == 11 && out[3] == 14);
    CHECK(vaddvq_s32(a) == 10 && vgetq_lane_s32(vrev64q_s32(a), 0) == 2);
    uint8x16_t bytes = vdupq_n_u8(200);
    CHECK(vgetq_lane_u8(vqaddq_u8(bytes, bytes), 5) == 255);
    return 0;
}

int processor_floats(void) {
    float in[4] = { 1, 4, 9, 16 }, out[4];
    vst1q_f32(out, vsqrtq_f32(vld1q_f32(in)));
    CHECK(out[0] == 1 && out[1] == 2 && out[2] == 3 && out[3] == 4);
    return 0;
}

int processor_wide(void) {
    CHECK(__clz(1u) == 31 && __rbit(1u) == 0x80000000u && __rev(0x01020304u) == 0x04030201u);
    return 0;
}
#endif
