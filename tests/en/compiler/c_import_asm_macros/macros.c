/* Macros, conditions, symbols with a value, sizes that wait for labels, and
   literal pools in the text of `asm` statements. The program jumps over what
   they make and compares its bytes with what the text stands for. Each
   function returns 0, or the line that failed. */
#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)

static int same(const unsigned char *found, const unsigned char *expected, unsigned long size) {
    unsigned long i;
    for (i = 0; i < size; i++) { if (found[i] != expected[i]) return 0; }
    return 1;
}

int macros_expand(void) {
    const unsigned char *found;
#if defined(__x86_64__) || defined(__aarch64__)
    static const unsigned char expected[] = {
        0x01, 0x07, 0x02, 0x03, 0x04, 0x05, 0x08, 0x09, 0x0d, 0x0e, 0x0e, 0x0f,
        0x0f, 0x10, 0x03, 0x02, 0x01, 0x15, 0x01, 0x06, 0x01, 0x09
    };
    __asm__(
#if defined(__x86_64__)
            "leaq 77f(%%rip), %0\n"
            "jmp 78f\n"
#else
            "adr %0, 77f\n"
            "b 78f\n"
#endif
            ".p2align 6\n"
            "77:\n"
            ".macro pair a, b=7, rest:vararg\n"
            ".byte \\a, \\b\n"
            ".ifnb \\rest\n"
            ".byte \\rest\n"
            ".endif\n"
            ".endm\n"
            "pair 1\n"
            "pair 2, 3, 4, 5\n"
            "pair b=9, a=8\n"
            ".irp x, 10, 11, 12\n"
            ".irpc y, 34\n"
            ".byte \\x + 0x\\y\n"
            ".endr\n"
            ".endr\n"
            ".macro down n\n"
            ".if \\n\n"
            ".byte \\n\n"
            "down \"(\\n-1)\"\n"
            ".else\n"
            ".exitm\n"
            ".endif\n"
            ".endm\n"
            "down 3\n"
            ".altmacro\n"
            ".macro sum a\n"
            "local here\n"
            "here: .byte a, . - here\n"
            ".endm\n"
            "sum %%(4*5+1)\n"
            "sum <6>\n"
            ".noaltmacro\n"
            ".purgem pair\n"
            ".macro pair\n"
            ".byte \\@\n"
            ".endm\n"
            "pair\n"
            ".balign 4\n"
            "78:" : "=r"(found));
    CHECK(same(found, expected, sizeof(expected)));
#endif
    return 0;
}

int symbols_and_conditions(void) {
    const unsigned char *found;
#if defined(__x86_64__) || defined(__aarch64__)
    static const unsigned char expected[] = {
        0x05, 0x0a, 0x06, 0x0c, 0x28, 0x01, 0x02, 0x03, 0x03, 0x41, 0x42, 0x43
    };
    __asm__(
#if defined(__x86_64__)
            "leaq 77f(%%rip), %0\n"
            "jmp 78f\n"
#else
            "adr %0, 77f\n"
            "b 78f\n"
#endif
            ".p2align 6\n"
            "77:\n"
            ".set size, 5\n"
            "count = size * 2\n"
            ".byte size, count\n"
            ".set size, size + 1\n"
            ".eqv twice, size * 2\n"
            ".byte size, twice\n"
            ".set size, 20\n"
            ".byte twice\n"
            ".set width, 2f - 1f\n"
            "1: .byte 1, 2, 3\n"
            "2: .byte width\n"
            ".ifdef width\n"
            ".byte 0x41\n"
            ".endif\n"
            ".ifc a b, a b\n"
            ".byte 0x42\n"
            ".else\n"
            ".error \"not the same\"\n"
            ".endif\n"
            ".if (2b - 1b) == 3 && size > 19\n"
            ".byte 0x43\n"
            ".elseif 1\n"
            ".byte 0x44\n"
            ".endif\n"
            ".ifeqs \"x y\", \"x  y\"\n"
            ".byte 0x45\n"
            ".endif\n"
            ".balign 4\n"
            "78:" : "=r"(found));
    CHECK(same(found, expected, sizeof(expected)));
#endif
    return 0;
}

int sizes_of_labels(void) {
    const unsigned char *found;
#if defined(__x86_64__) || defined(__aarch64__)
    static const unsigned char expected[] = {
        0x09, 0x90, 0x90, 0x90, 0x90, 0x01, 0x02, 0x03, 0x04, 0x05, 0xcc, 0xcc,
        0x0a, 0x34, 0x12, 0x00, 0x00, 0xc0, 0x3f, 0x01, 0x44, 0x33, 0x22, 0x11,
        0xff, 0xff
    };
    __asm__(
#if defined(__x86_64__)
            "leaq 77f(%%rip), %0\n"
            "jmp 78f\n"
#else
            "adr %0, 77f\n"
            "b 78f\n"
#endif
            ".p2align 6\n"
            "77:\n"
            "1: .byte 9\n"
            "2: .skip -(((4f - 3f) - (2b - 1b)) > 0) * ((4f - 3f) - (2b - 1b)), 0x90\n"
            "3: .byte 1, 2, 3, 4, 5\n"
            "4: .org 1b + 12, 0xcc\n"
            ".uleb128 4b - 1b\n"
            ".fill 2b - 1b, 2, 0x1234\n"
            ".float 0f:3fc00000\n"
            ".byte 1\n"
            ".balignw 4, 0x5566\n"
            ".p2alignl 3, 0x11223344\n"
            ".ds.b 2, -1\n"
            ".balign 2, 0\n"
            ".balign 4\n"
            "78:" : "=r"(found));
    CHECK(same(found, expected, sizeof(expected)));
#endif
    return 0;
}

int macros_of_instructions(void) {
    const unsigned char *found;
#if defined(__x86_64__)
    static const unsigned char expected[] = {
        0x48, 0x89, 0xc1, 0x53, 0x41, 0x54, 0x41, 0x55, 0x48, 0x83, 0xec, 0x18,
        0x89, 0x44, 0x24, 0x10, 0x0f, 0x1f, 0x00, 0x0f, 0x1f, 0x00
    };
    __asm__("leaq 77f(%%rip), %0\n"
            "jmp 78f\n"
            "77:\n"
            ".macro move from:req, to:req\n"
            "movq \\from, \\to\n"
            ".endm\n"
            "move %%rax, %%rcx\n"
            ".irp r, rbx, r12, r13\n"
            "pushq %%\\r\n"
            ".endr\n"
            ".set frame, 24\n"
            "subq $frame, %%rsp\n"
            "movl %%eax, frame - 8(%%rsp)\n"
            ".rept 2\n"
            ".nops 3\n"
            ".endr\n"
            "78:" : "=r"(found));
    CHECK(same(found, expected, sizeof(expected)));
#elif defined(__aarch64__)
    static const unsigned char expected[] = {
        0xc0, 0x00, 0x00, 0x58, 0x81, 0x00, 0x00, 0x18, 0xc2, 0x00, 0x00, 0x9c,
        0x43, 0x00, 0x00, 0x98, 0x44, 0x00, 0x00, 0x58, 0x05, 0x00, 0x00, 0x00,
        0x88, 0x77, 0x66, 0x55, 0x44, 0x33, 0x22, 0x11, 0x00, 0xff, 0xee, 0xdd,
        0xcc, 0xbb, 0xaa, 0x99, 0x88, 0x77, 0x66, 0x55, 0x44, 0x33, 0x22, 0x11,
        0x85, 0x00, 0x00, 0x58, 0xe6, 0x14, 0x00, 0xf9, 0x41, 0x80, 0x00, 0x91,
        0x00, 0x00, 0x00, 0x00, 0xfe, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff
    };
    long eight, word;
    double eighth;
    __asm__("adr %0, 77f\n"
            "b 78f\n"
            ".p2align 4\n"
            "77:\n"
            "ldr x0, =0x1122334455667788\n"
            "ldr w1, =5\n"
            "ldr q2, =0x112233445566778899aabbccddeeff00\n"
            "ldrsw x3, =5\n"
            "ldr x4, =0x1122334455667788\n"
            ".ltorg\n"
            ".macro constant r, v\n"
            "ldr \\r, =\\v\n"
            ".endm\n"
            "constant x5, -2\n"
            ".set field, 40\n"
            "str x6, [x7, field]\n"
            "add x1, x2, field - 8\n"
            ".pool\n"
            "78:" : "=r"(found));
    CHECK(same(found, expected, sizeof(expected)));
    /* Without .ltorg the literals stand after the function. */
    __asm__("ldr %0, =0x123456789abcdef0\n\tldr %w1, =77\n\tldr %d2, =0x4020000000000000"
            : "=r"(eight), "=r"(word), "=w"(eighth));
    CHECK(eight == 0x123456789abcdef0 && (int)word == 77 && eighth == 8.0);
#endif
    return 0;
}
