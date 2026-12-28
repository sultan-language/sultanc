/* Text of x86-64 in Intel's syntax, after `.intel_syntax`. The program jumps
   over the first and compares its bytes with the encodings the text stands
   for. Each function returns 0, or the line that failed. */
#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)

#if defined(__x86_64__)
static int same(const unsigned char *found, const unsigned char *expected, unsigned long size) {
    unsigned long i;
    for (i = 0; i < size; i++) { if (found[i] != expected[i]) return 0; }
    return 1;
}
#endif

int intel_code(void) {
#if defined(__x86_64__)
    const unsigned char *found;
    static const unsigned char expected[] = {
        0xb8, 0x01, 0x00, 0x00, 0x00, 0x48, 0xc7, 0xc0, 0xfb, 0xff, 0xff, 0xff,
        0x48, 0xb8, 0xbc, 0x9a, 0x78, 0x56, 0x34, 0x12, 0x00, 0x00, 0xb8, 0x09,
        0x00, 0x00, 0x00, 0xb8, 0x12, 0x00, 0x00, 0x00, 0xc6, 0x00, 0x05, 0x66,
        0xc7, 0x04, 0x18, 0x05, 0x00, 0xc7, 0x44, 0x98, 0xf8, 0x05, 0x00, 0x00,
        0x00, 0x8b, 0x44, 0x43, 0x08, 0x8b, 0x44, 0x98, 0x08, 0x64, 0x48, 0x8b,
        0x04, 0x25, 0x00, 0x00, 0x00, 0x00, 0x8b, 0x05, 0x10, 0x00, 0x00, 0x00,
        0x8a, 0x04, 0x25, 0x34, 0x12, 0x00, 0x00, 0x48, 0xa1, 0x88, 0x77, 0x66,
        0x55, 0x44, 0x33, 0x22, 0x11, 0x0f, 0xb7, 0x00, 0x48, 0x63, 0x00, 0x48,
        0x0f, 0xbe, 0xc1, 0x67, 0x48, 0x8d, 0x40, 0x01, 0x47, 0x03, 0x84, 0xec,
        0x78, 0x56, 0x34, 0x12, 0x48, 0x6b, 0x03, 0x05, 0x0f, 0xa5, 0x18, 0x48,
        0x87, 0x18, 0xf0, 0x48, 0x0f, 0xc7, 0x08, 0xff, 0x30, 0xff, 0x10, 0xff,
        0x28, 0x90, 0x90, 0xf3, 0xa4, 0xec, 0xdb, 0x28, 0xdc, 0xe9, 0xde, 0xe1,
        0xde, 0x00, 0x66, 0x48, 0x0f, 0x6e, 0xc8, 0xf2, 0x0f, 0x2a, 0x00, 0xf2,
        0x0f, 0xc2, 0x00, 0x02, 0x66, 0x0f, 0x78, 0xc0, 0x05, 0x06, 0x66, 0x0f,
        0x3a, 0x20, 0x00, 0x03, 0xc5, 0xf4, 0x58, 0x00, 0x62, 0xf1, 0x74, 0x99,
        0x58, 0xc2, 0x62, 0xf1, 0xf5, 0x58, 0x58, 0x58, 0x01, 0xc5, 0xfd, 0x5a,
        0x00, 0xc4, 0xe1, 0xf3, 0x2a, 0x00, 0x62, 0xf3, 0x7d, 0x48, 0x66, 0x08,
        0x05, 0xc4, 0xe2, 0x60, 0xf2, 0x00, 0xc4, 0xe2, 0x70, 0xf7, 0x00
    };
    __asm__("leaq 1f(%%rip), %0\n"
            "jmp 2f\n"
            "1:\n"
            ".intel_syntax noprefix\n"
            "mov eax, 1\n"
            "mov rax, -5\n"
            "mov rax, 0x123456789abc\n"
            "mov eax, (1 + 2) * 3\n"
            "mov eax, 1 shl 4 or 2\n"
            "mov byte ptr [rax], 5\n"
            "mov word ptr [rax + rbx], 5\n"
            "mov dword ptr [rax + rbx*4 - 8], 5\n"
            "mov eax, [rbx + 2*rax + 4*2]\n"
            "mov eax, 8[rax][rbx*4]\n"
            "mov rax, qword ptr fs:[0]\n"
            "mov eax, dword ptr [rip + 16]\n"
            "mov al, byte ptr [0x1234]\n"
            "movabs rax, [0x1122334455667788]\n"
            "movzx eax, word ptr [rax]\n"
            "movsxd rax, dword ptr [rax]\n"
            "movsx rax, cl\n"
            "lea rax, [eax + 1]\n"
            "add r8d, dword ptr [r12 + r13*8 + 0x12345678]\n"
            "imul rax, qword ptr [rbx], 5\n"
            "shld dword ptr [rax], ebx, cl\n"
            "xchg rbx, [rax]\n"
            "lock cmpxchg16b xmmword ptr [rax]\n"
            "push qword ptr [rax]\n"
            "call qword ptr [rax]\n"
            "jmp fword ptr [rax]\n"
            "nop\n"
            "nop\n"
            "rep movs byte ptr es:[rdi], byte ptr [rsi]\n"
            "in al, dx\n"
            "fld tbyte ptr [rax]\n"
            "fsub st(1), st\n"
            "fsubrp st(1), st\n"
            "fiadd word ptr [rax]\n"
            "movq xmm1, rax\n"
            "cvtsi2sd xmm0, dword ptr [rax]\n"
            "cmpsd xmm0, qword ptr [rax], 2\n"
            "extrq xmm0, 5, 6\n"
            "pinsrb xmm0, byte ptr [rax], 3\n"
            "vaddps ymm0, ymm1, ymmword ptr [rax]\n"
            "vaddps zmm0%{k1%}%{z%}, zmm1, zmm2, %{rn-sae%}\n"
            "vaddpd zmm3, zmm1, qword ptr [rax + 8]%{1to8%}\n"
            "vcvtpd2ps xmm0, ymmword ptr [rax]\n"
            "vcvtsi2sd xmm0, xmm1, qword ptr [rax]\n"
            "vfpclassps k1, zmmword ptr [rax], 5\n"
            "andn eax, ebx, [rax]\n"
            "bextr eax, [rax], ecx\n"
            ".att_syntax prefix\n"
            "2:" : "=r"(found));
    CHECK(same(found, expected, sizeof expected));
#endif
    return 0;
}

int intel_values(void) {
#if defined(__x86_64__)
    long numbers[3] = {5, 7, 9}, sum;
    int total = 40;
    __asm__(".intel_syntax noprefix\n"
            "mov rax, qword ptr [rdx + 8]\n"
            "add rax, [rdx + rcx*8]\n"
            ".att_syntax prefix" : "=&a"(sum) : "d"(numbers), "c"(2L) : "memory");
    CHECK(sum == 16);
    __asm__(".intel_syntax noprefix\n"
            "mov eax, 2\n"
            ".att_syntax prefix\n"
            "addl %%eax, %0" : "+r"(total) : : "eax");
    CHECK(total == 42);
#endif
    return 0;
}
