/* The tiles of AMX, by name and as values, and vectors of AVX10.2, where the
   processor and the system have them. Each function returns 0, or the line that failed. */
#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)

#if defined(__x86_64__) && defined(__linux__)
#include <immintrin.h>
#define TILES __attribute__((target("amx-tile,amx-int8,amx-bf16")))

static signed char left[16][64], right[16][64];
static int before[16][16], after[16][16];

/* Asks the system for the registers (arch_prctl, ARCH_REQ_XCOMP_PERM). */
static int have_tiles(void) {
    long answer;
    unsigned a = 7, b, c = 0, d;
    __asm__("cpuid" : "+a"(a), "=b"(b), "+c"(c), "=d"(d));
    if (!(d >> 22 & 1) || !(d >> 24 & 1) || !(d >> 25 & 1)) return 0;
    __asm__ volatile("syscall" : "=a"(answer) : "0"(158L), "D"(0x1023L), "S"(18L) : "rcx", "r11", "memory");
    return answer == 0;
}

static int product(int row, int column, int inner) {
    int k, total = before[row][column];
    for (k = 0; k < inner; k++) total += left[row][k] * right[k / 4][column * 4 + k % 4];
    return total;
}

TILES static int values(int rows, int inner, int columns) {
    __tile1024i a = {rows, inner}, b = {inner / 4, columns * 4}, c = {rows, columns * 4};
    int i, j;
    __tile_loadd(&a, left, 64);
    __tile_loadd(&b, right, 64);
    __tile_loadd(&c, before, 64);
    __tile_dpbssd(&c, a, b);
    __tile_stored(after, 64, c);
    for (i = 0; i < rows; i++) {
        for (j = 0; j < columns; j++) CHECK(after[i][j] == product(i, j, inner));
    }
    return 0;
}

TILES static int named(void) {
    struct { unsigned char palette, row, unused[14]; unsigned short bytes[16]; unsigned char rows[16]; } shape = {1};
    int i, j;
    for (i = 0; i < 3; i++) { shape.rows[i] = 16; shape.bytes[i] = 64; }
    _tile_loadconfig(&shape);
    _tile_loadd(0, before, 64);
    _tile_loadd(1, left, 64);
    _tile_stream_loadd(2, right, 64);
    _tile_dpbssd(0, 1, 2);
    _tile_stored(0, after, 64);
    _tile_release();
    for (i = 0; i < 16; i++) {
        for (j = 0; j < 16; j++) CHECK(after[i][j] == product(i, j, 64));
    }
    return 0;
}

/* The version of AVX10 (CPUID.24H:EBX). */
static int vector_version(void) {
    unsigned a = 7, b, c = 1, d;
    __asm__("cpuid" : "+a"(a), "=b"(b), "+c"(c), "=d"(d));
    if (!(d >> 19 & 1)) return 0;
    a = 0x24;
    c = 0;
    __asm__("cpuid" : "+a"(a), "=b"(b), "+c"(c), "=d"(d));
    return b & 0xff;
}

__attribute__((target("avx10.2-512"))) static int newer(void) {
    __m512 a = _mm512_set1_ps(1.5f), b = _mm512_set1_ps(-2.5f);
    float found[16];
    int whole[16];
    _mm512_storeu_ps(found, _mm512_minmax_ps(a, b, 0));
    CHECK(found[0] == -2.5f && found[15] == -2.5f);
    _mm512_storeu_si512(whole, _mm512_cvttsps_epi32(_mm512_set1_ps(1e20f)));
    CHECK(whole[0] == 0x7fffffff && whole[15] == 0x7fffffff);
    return 0;
}
#endif

int vectors(void) {
#if defined(__x86_64__) && defined(__linux__)
    if (vector_version() >= 2) return newer();
#endif
    return 0;
}

int tiles(void) {
#if defined(__x86_64__) && defined(__linux__)
    int i;
    if (!have_tiles()) return 0;
    for (i = 0; i < 1024; i++) { left[i / 64][i % 64] = (signed char)(i * 37 + 11); right[i / 64][i % 64] = (signed char)(i * 91 - 7); }
    for (i = 0; i < 256; i++) before[i / 16][i % 16] = i * i;
    CHECK(values(16, 64, 16) == 0);
    CHECK(values(5, 12, 7) == 0);
    CHECK(named() == 0);
#endif
    return 0;
}
