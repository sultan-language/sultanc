/* Vectors wider than 16 bytes, records aligned above the stack, the
   processors' instructions in `asm`, and the edge values of the headers'
   functions. Each function returns 0, or the line that failed. */
#include <stdarg.h>
#include <stdint.h>
#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)

/* A record whose alignment is above the stack's: its copy and the result are
   aligned, whoever calls. */
struct line { _Alignas(64) int64_t words[8]; };
struct half_line { _Alignas(32) int64_t words[4]; };

static struct line turn(struct half_line h, struct line l, int *wrong) {
    struct line r = l;
    *wrong = ((uintptr_t)&h & 31) != 0 || ((uintptr_t)&l & 63) != 0;
    r.words[0] = h.words[3];
    return r;
}
struct line (*volatile turn_address)(struct half_line, struct line, int *) = turn;

int aligned_records(int shift) {
    char before[1 + (shift & 15)];
    struct half_line h = {{ 1, 2, 3, 4 }};
    struct line l = {{ 5, 6, 7, 8, 9, 10, 11, 12 }}, r;
    int wrong = 1;
    before[0] = 1;
    r = turn_address(h, l, &wrong);
    CHECK(!wrong && before[0] == 1);
    CHECK(r.words[0] == 4 && r.words[7] == 12);
    return 0;
}

#if defined(__x86_64__)
#include <immintrin.h>

_Static_assert(sizeof(__m256i) == 32 && __alignof__(__m256i) == 32, "__m256i");
_Static_assert(sizeof(__m512i) == 64 && __alignof__(__m512i) == 64, "__m512i");
_Static_assert(sizeof(__mmask64) == 8, "__mmask64");
#if defined(__AVX2__) && !defined(__AVX__)
#error "AVX2 without AVX"
#endif

typedef struct { double a; int b; } pair;

__attribute__((target("avx2"))) static __m256d add_nine(__m256d a, __m256d b, __m256d c, __m256d d,
    __m256d e, __m256d f, __m256d g, __m256d h, __m256d on_stack) {
    __m256d s = _mm256_add_pd(_mm256_add_pd(a, b), _mm256_add_pd(c, d));
    s = _mm256_add_pd(s, _mm256_add_pd(_mm256_add_pd(e, f), _mm256_add_pd(g, h)));
    return _mm256_sub_pd(on_stack, s);
}
__m256d (*volatile add_nine_address)(__m256d, __m256d, __m256d, __m256d,
    __m256d, __m256d, __m256d, __m256d, __m256d) = add_nine;

/* The arguments after `...` where va_arg looks for them, behind vectors that
   are on the stack. */
__attribute__((target("avx2"))) static int after_vectors(__m256d a, __m256d b, __m256d c, __m256d d,
    __m256d e, __m256d f, __m256d g, __m256d h, __m256d i, int n, ...) {
    va_list l;
    va_start(l, n);
    long word = va_arg(l, long);
    pair p = va_arg(l, pair);
    double last = va_arg(l, double);
    va_end(l);
    return _mm256_cvtsd_f64(i) == 9 && word == 77 && p.a == 1.5 && p.b == 5 && last == 2.5;
}
int (*volatile after_vectors_address)(__m256d, __m256d, __m256d, __m256d,
    __m256d, __m256d, __m256d, __m256d, __m256d, int, ...) = after_vectors;

__attribute__((target("avx2"))) static int with_avx2(void) {
    __m256d one = _mm256_set1_pd(1), nine = _mm256_setr_pd(9, 10, 11, 12), r;
    pair p = { 1.5, 5 };
    r = add_nine_address(one, one, one, one, one, one, one, one, nine);
    CHECK(_mm256_movemask_pd(_mm256_cmp_pd(r, _mm256_setr_pd(1, 2, 3, 4), _CMP_EQ_OQ)) == 15);
    CHECK(after_vectors_address(one, one, one, one, one, one, one, one, nine, 1, 77L, p, 2.5));
    /* Shift counts past the width. */
    __m256i v = _mm256_set1_epi32(-8);
    CHECK(_mm256_extract_epi32(_mm256_sllv_epi32(v, _mm256_set1_epi32(32)), 3) == 0);
    CHECK(_mm256_extract_epi32(_mm256_srav_epi32(v, _mm256_set1_epi32(99)), 3) == -1);
    /* A YMM register in `asm`, by a letter and by its name. */
    __m256i w;
    __asm__("vpaddd %1, %1, %0" : "=x"(w) : "x"(v));
    CHECK(_mm256_extract_epi32(w, 7) == -16);
    __asm__("vpxor %%ymm9, %%ymm9, %%ymm9\n\tvpsubd %1, %%ymm9, %0" : "=x"(w) : "x"(v) : "ymm9");
    CHECK(_mm256_extract_epi32(w, 6) == 8);
    return 0;
}

__attribute__((target("avx512f,avx512bw,avx512vl"))) static __m512i masked(__m512i a, __mmask16 k) {
    return _mm512_maskz_add_epi32(k, a, a);
}
__m512i (*volatile masked_address)(__m512i, __mmask16) = masked;

__attribute__((target("avx512f,avx512bw,avx512vl"))) static int with_avx512(void) {
    __m512i a = _mm512_set1_epi32(21), r = masked_address(a, 0x8001);
    CHECK(_mm512_cmpeq_epi32_mask(r, _mm512_set1_epi32(42)) == 0x8001);
    CHECK(_mm512_reduce_add_epi32(r) == 84);
    __mmask16 k = 0x0F0F, not;
    __asm__("knotw %1, %0" : "=k"(not) : "k"(k));
    CHECK(not == 0xF0F0);
    __asm__("vpaddd %2, %2, %0%{%1%}%{z%}" : "=v"(r) : "Yk"(k), "v"(a));
    CHECK(_mm512_cmpeq_epi32_mask(r, _mm512_set1_epi32(42)) == k);
    return 0;
}

int processor_wide_vectors(void) {
    int failed;
    if (__builtin_cpu_supports("avx2") && (failed = with_avx2()) != 0) return failed;
    if (__builtin_cpu_supports("avx512f") && __builtin_cpu_supports("avx512bw") && __builtin_cpu_supports("avx512vl")
        && (failed = with_avx512()) != 0) return failed;
    return 0;
}

int processor_edges(void) {
    /* MOVD between a vector and a 64-bit register is MOVQ, both ways. */
    __m128i v;
    long long in = 0x1122334455667788LL, out = 0;
    __asm__("movd %1, %0" : "=x"(v) : "r"(in));
    __asm__("movd %1, %0" : "=r"(out) : "x"(v));
    CHECK(out == in);
    CHECK(_mm_cvtsi128_si32(_mm_slli_epi32(_mm_set1_epi32(1), 32)) == 0);
    CHECK(_mm_cvtsi128_si32(_mm_srai_epi32(_mm_set1_epi32(-8), 40)) == -1);
    volatile float large = 4e9f;
    CHECK(_mm_cvttss_si32(_mm_set_ss(large)) == INT32_MIN);
    return 0;
}
#elif defined(__aarch64__)
#include <arm_neon.h>

_Static_assert(sizeof(int32x4x4_t) == 64 && _Alignof(int32x4_t) == 16, "int32x4x4_t");

static uint32_t float_bits(float x) { union { float f; uint32_t u; } v; v.f = x; return v.u; }

int processor_wide_vectors(void) {
    int32_t in[16], out[16];
    int i;
    for (i = 0; i < 16; i++) in[i] = i;
    int32x4x4_t four = vld4q_s32(in);
    CHECK(vgetq_lane_s32(four.val[1], 2) == 9);
    vst1q_s32_x4(out, four);
    CHECK(out[4] == 1 && out[15] == 15);
    return 0;
}

int processor_edges(void) {
    /* A widening shift by the width itself, as SHLL does. */
    CHECK(vgetq_lane_u16(vshll_n_u8(vdup_n_u8(0xAB), 8), 7) == 0xAB00);
    CHECK(vgetq_lane_s64(vshll_n_s32(vdup_n_s32(-2), 32), 1) == -0x200000000LL);
    CHECK(vgetq_lane_s32(vshlq_s32(vdupq_n_s32(-8), vdupq_n_s32(-40)), 0) == -1);
    CHECK(vget_lane_s32(vqshl_s32(vdup_n_s32(1), vdup_n_s32(31)), 0) == INT32_MAX);
    /* Negation changes the sign of every value, a NaN's too. */
    volatile float nan = __builtin_nanf("0x1");
    CHECK(float_bits(-nan) == (float_bits(nan) ^ 0x80000000u));
    CHECK(float_bits(vget_lane_f32(vneg_f32(vdup_n_f32(nan)), 1)) == (float_bits(nan) ^ 0x80000000u));
    /* The number wins over a quiet NaN; a conversion saturates. */
    CHECK(vget_lane_f32(vmaxnm_f32(vdup_n_f32(nan), vdup_n_f32(2)), 0) == 2);
    CHECK(vget_lane_s32(vcvt_s32_f32(vdup_n_f32(nan)), 0) == 0);
    CHECK(vget_lane_s32(vcvt_s32_f32(vdup_n_f32(3e9f)), 0) == INT32_MAX);
    return 0;
}
#endif
