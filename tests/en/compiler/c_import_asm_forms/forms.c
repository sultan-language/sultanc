/* Instructions and directives of many kinds in one `asm` statement each. The
   program jumps over them and compares their bytes with the encodings the text
   stands for. Each function returns 0, or the line that failed. */
#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)

static int same(const unsigned char *found, const unsigned char *expected, unsigned long size) {
    unsigned long i;
    for (i = 0; i < size; i++) { if (found[i] != expected[i]) return 0; }
    return 1;
}

int forms_code(void) {
    const unsigned char *found;
#if defined(__x86_64__)
    static const unsigned char expected[] = {
        0xf2, 0x48, 0x0f, 0x38, 0xf1, 0xc8, 0x66, 0x0f, 0x38, 0x00, 0xd1, 0x66,
        0x44, 0x0f, 0x38, 0xdc, 0x0c, 0xf7, 0x49, 0x0f, 0xc7, 0x4c, 0x24, 0x10,
        0xdf, 0x6d, 0xfc, 0xd9, 0xcb, 0x49, 0xbb, 0x88, 0x77, 0x66, 0x55, 0x44,
        0x33, 0x22, 0x11, 0xb8, 0x01, 0x00, 0x00, 0x00, 0x48, 0x81, 0xc4, 0x80,
        0x00, 0x00, 0x00, 0x48, 0x83, 0xc4, 0x80, 0x66, 0x0f, 0x3a, 0x44, 0xe3,
        0x11, 0xf3, 0xa4, 0xf0, 0xff, 0x4a, 0x08, 0x0f, 0x1f, 0x44, 0x00, 0x00,
        0x4c, 0x69, 0x4c, 0x4b, 0x08, 0x2c, 0x01, 0x00, 0x00, 0x66, 0x0f, 0xbc,
        0xc8, 0x01, 0x02, 0x90, 0x40, 0x0f, 0x94, 0xc6, 0xc5, 0xec, 0x58, 0xd9,
        0x62, 0xf2, 0x75, 0xd3, 0x50, 0x50, 0x10, 0x62, 0xf2, 0x7d, 0x49, 0x92,
        0x2c, 0xa6, 0x62, 0x52, 0xad, 0x18, 0xb9, 0xd9, 0xc5, 0xf8, 0x92, 0xd0,
        0x62, 0xf1, 0x75, 0x28, 0xfe, 0x52, 0x01, 0xc4, 0xe1, 0x78, 0x28, 0xd1,
        0x48, 0x8b, 0x84, 0x24, 0x08, 0x00, 0x00, 0x00, 0xc5, 0x7c, 0x11, 0xc1,
        0xc4, 0xc2, 0xf1, 0xf7, 0x5d, 0x00, 0xf3, 0x90, 0xf3, 0x90, 0xe9, 0x61,
        0xff, 0xff, 0xff
    };
    __asm__("leaq 1f(%%rip), %0\n"
            "jmp 2f\n"
            ".p2align 6\n"
            "1:\n"
            "crc32q %%rax, %%rcx\n"
            "pshufb %%xmm1, %%xmm2\n"
            "aesenc (%%rdi,%%rsi,8), %%xmm9\n"
            "cmpxchg16b 16(%%r12)\n"
            "fildll -4(%%rbp)\n"
            "fxch %%st(3)\n"
            "movabsq $0x1122334455667788, %%r11\n"
            "movl $1, %%eax\n"
            "addq $128, %%rsp\n"
            "addq $-128, %%rsp\n"
            "pclmulqdq $17, %%xmm3, %%xmm4\n"
            "rep movsb\n"
            "lock; decl 8(%%rdx)\n"
            ".p2align 3\n"
            "imulq $300, 8(%%rbx,%%rcx,2), %%r9\n"
            "bsfw %%ax, %%cx\n"
            ".byte 1, 2\n"
            ".balign 8\n"
            "sete %%sil\n"
            "vaddps %%ymm1, %%ymm2, %%ymm3\n"
            "vpdpbusd 64(%%rax)%{1to16%}, %%zmm17, %%zmm2%{%%k3%}%{z%}\n"
            "vgatherdps (%%rsi,%%zmm4,4), %%zmm5%{%%k1%}\n"
            "vfmadd231sd %{rn-sae%}, %%xmm9, %%xmm10, %%xmm11\n"
            "kmovw %%eax, %%k2\n"
            "%{evex%} vpaddd 32(%%rdx), %%ymm1, %%ymm2\n"
            "%{vex3%} vmovaps %%xmm1, %%xmm2\n"
            "%{disp32%} movq 8(%%rsp), %%rax\n"
            "vmovups.s %%ymm8, %%ymm1\n"
            "shlxq %%rcx, (%%r13), %%rbx\n"
            ".rept 2\n"
            "pause\n"
            ".endr\n"
            "jmp 1b\n"
            "2:" : "=r"(found));
#elif defined(__aarch64__)
    static const unsigned char expected[] = {
        0x62, 0x7c, 0xa1, 0xc8, 0xc5, 0x00, 0xe4, 0xb8, 0x41, 0x5c, 0xc3, 0x9a,
        0xe3, 0x24, 0x00, 0x4f, 0x41, 0x18, 0xc3, 0x4f, 0x81, 0x08, 0xff, 0xad,
        0xe7, 0x3f, 0x10, 0xb2, 0x41, 0x0c, 0x1d, 0x33, 0x09, 0x01, 0x08, 0xb7,
        0x43, 0xd0, 0x3b, 0xd5, 0x25, 0x7e, 0x0b, 0xd5, 0x03, 0x10, 0x6f, 0x1e,
        0x01, 0x02, 0x03, 0x00, 0x1f, 0x20, 0x03, 0xd5, 0x24, 0x18, 0x45, 0xfa,
        0x41, 0xa0, 0x9f, 0x0c
    };
    __asm__(".arch_extension lse\n"
            ".arch_extension crc\n"
            "adr %0, 1f\n"
            "b 2f\n"
            ".p2align 3\n"
            "1:\n"
            "cas x1, x2, [x3]\n"
            "ldaddal w4, w5, [x6]\n"
            "crc32cx w1, w2, x3\n"
            "movi v3.4s, 7, lsl 8\n"
            "fmla v1.2d, v2.2d, v3.d[1]\n"
            "ldp q1, q2, [x4, -32]!\n"
            "mov x7, 0xffff0000ffff0000\n"
            "bfi w1, w2, 3, 4\n"
            "tbnz x9, 33, 2f\n"
            "mrs x3, tpidr_el0\n"
            "dc civac, x5\n"
            "fmov d3, 1.5\n"
            ".byte 1, 2, 3\n"
            ".p2align 3\n"
            "ccmp x1, 5, 4, ne\n"
            "st1 {v1.8b, v2.8b}, [x2], 16\n"
            "2:" : "=r"(found));
#endif
    CHECK(same(found, expected, sizeof(expected)));
    return 0;
}

int forms_data(void) {
    const unsigned char *found;
#if defined(__x86_64__) || defined(__aarch64__)
    static const unsigned char expected[] = {
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xf8, 0x3f, 0x9a, 0x99, 0x99, 0x99,
        0x99, 0x99, 0xb9, 0xbf, 0x00, 0x00, 0x50, 0x40, 0xc2, 0x16, 0x01, 0x00,
        0x00, 0xff, 0xee, 0xdd, 0xcc, 0xbb, 0xaa, 0x99, 0x88, 0x77, 0x66, 0x55,
        0x44, 0x33, 0x22, 0x11, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00,
        0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xfe, 0xff, 0x61, 0x00,
        0x07, 0x00, 0x07, 0x00, 0x07, 0x00, 0xe5, 0x8e, 0x26, 0xc0, 0xbb, 0x78,
        0x61, 0x09, 0x62, 0x41, 0x74, 0x65, 0x78, 0x74, 0x00, 0x09, 0x09, 0x09,
        0x58, 0x00, 0x00, 0x00
    };
    __asm__(
#if defined(__x86_64__)
            "leaq 1f(%%rip), %0\n"
            "jmp 2f\n"
#else
            "adr %0, 1f\n"
            "b 2f\n"
#endif
            ".p2align 3\n"
            "1:\n"
            ".double 1.5, -0.1\n"
            ".float 3.25, 1e-40\n"
            ".octa 0x112233445566778899aabbccddeeff00\n"
            ".quad 1 << 40, -1\n"
            ".short 3 - 5, 0x61\n"
            ".p2align 2\n"
            ".fill 3, 2, 7\n"
            ".uleb128 624485\n"
            ".sleb128 -123456\n"
            ".ascii \"a\\tb\\101\"\n"
            ".string \"text\"\n"
            ".space 3, 9\n"
            ".balign 4\n"
            ".long 2f - 1b\n"
            ".p2align 2\n"
            "2:" : "=r"(found));
    CHECK(same(found, expected, sizeof(expected)));
#endif
    return 0;
}

/* A vector register printed at its three widths. */
int forms_registers(void) {
#if defined(__x86_64__)
    static const unsigned char expected[] = {
        0xc5, 0xe0, 0x58, 0xdb, 0xc5, 0xe4, 0x58, 0xdb, 0x62, 0xf1, 0x64, 0x48, 0x58, 0xdb
    };
    const unsigned char *found;
    register double value __asm__("xmm3") = 1.5;
    __asm__("leaq 1f(%%rip), %0\n"
            "jmp 2f\n"
            "1:\n"
            "vaddps %x1, %x1, %x1\n"
            "vaddps %t1, %t1, %t1\n"
            "vaddps %g1, %g1, %g1\n"
            "2:" : "=r"(found) : "x"(value) : "ymm4", "zmm5");
    CHECK(same(found, expected, sizeof(expected)));
#endif
    return 0;
}

/* A shift loses the high bits of a number; a product stands beside a symbol. */
int forms_numbers_of_text[4] = {5, 6, 7, 8};
int forms_numbers(void) {
#if defined(__x86_64__)
    long number;
    __asm__("movabsq $-9 << 4, %0" : "=r"(number));
    CHECK(number == -144);
#if defined(__linux__)
    __asm__("movslq forms_numbers_of_text + 2*4(%%rip), %0" : "=r"(number) : "m"(forms_numbers_of_text));
    CHECK(number == 7);
#endif
#endif
    return 0;
}
