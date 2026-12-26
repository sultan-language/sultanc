/* What only the linker can fill: short distances in data, and the branches of
   a few bits to a global label, which another file could define. Each function
   returns 0, or the number of the first wrong result. */
#if defined(__ELF__) && (defined(__x86_64__) || defined(__aarch64__))
struct distances { long long wide; short half; signed char byte; char pad; int word; int target; };

int distances_in_data(void) {
    extern const struct distances short_distances;
    const struct distances *d = &short_distances;
    __asm__(".pushsection .rodata\n"
            ".p2align 3\n"
            ".globl short_distances\n.globl short_target\n"
            "short_distances:\n"
#if defined(__x86_64__)
            ".quad short_target - .\n"
            ".short short_target - .\n"
            ".byte short_target - .\n"
#else
            ".xword short_target - .\n"
            ".hword short_target - .\n"
            ".byte 6\n"
#endif
            ".byte 0\n"
            ".long short_target - .\n"
            "short_target: .long 61\n"
            ".popsection");
    if (d->wide != 16) return 1;
    if (d->half != 8) return 2;
    if (d->byte != 6) return 3;
    if (d->word != 4) return 4;
    if (d->target != 61) return 5;
    return 0;
}

/* The place in another section: no assembler knows how far that is. */
struct far_distances { long long wide; short half; short pad; int word; };

int distances_to_a_section(void) {
    const struct far_distances *d;
    const char *place, *target;
    __asm__(".pushsection .rodata.far_target,\"a\"\n"
            "1: .long 62\n"
            ".popsection\n"
            ".pushsection .rodata\n"
            ".p2align 3\n"
#if defined(__x86_64__)
            "2: .quad 1b - .\n"
            ".short 1b - .\n"
            ".short 0\n"
            ".long 1b - .\n"
            ".popsection\n"
            "leaq 2b(%%rip), %0\n"
            "leaq 1b(%%rip), %1"
#else
            "2: .xword 1b - .\n"
            ".hword 1b - .\n"
            ".hword 0\n"
            ".word 1b - .\n"
            ".popsection\n"
            "adrp %0, 2b\n"
            "add %0, %0, :lo12:2b\n"
            "adrp %1, 1b\n"
            "add %1, %1, :lo12:1b"
#endif
            : "=&r"(d), "=&r"(target));
    place = (const char *)d;
    if (*(const int *)target != 62) return 1;
    if (place + d->wide != target) return 2;
    if (place + 8 + d->half != target) return 3;
    if (place + 12 + d->word != target) return 4;
    return 0;
}

int branches(void) {
    int result = 0;
#if defined(__aarch64__)
    unsigned long place, value;
    __asm__(".globl near_zero, near_bit, near_equal, near_word, near_end\n"
            "mov %w0, #1\n"
            "cbz wzr, near_zero\n"
            "mov %w0, #100\n"
            "near_zero: tbz %w0, #1, near_bit\n"
            "mov %w0, #101\n"
            "near_bit: cmp wzr, wzr\n"
            "b.eq near_equal\n"
            "mov %w0, #102\n"
            "near_equal: adr %1, near_word\n"
            "ldr %w2, near_word\n"
            "b near_end\n"
            "near_word: .word 88\n"
            "near_end:" : "=&r"(result), "=&r"(place), "=&r"(value) : : "cc");
    if (result != 1) return 1;
    if (value != 88) return 2;
    if (*(int *)place != 88) return 3;
#else
    __asm__(".globl near_jump, near_equal\n"
            "movl $1, %0\n"
            "jmp near_jump\n"
            "movl $100, %0\n"
            "near_jump: cmpl %0, %0\n"
            "je near_equal\n"
            "movl $101, %0\n"
            "near_equal:" : "=&r"(result) : : "cc");
    if (result != 1) return 1;
#endif
    return 0;
}
#else
int distances_in_data(void) { return 0; }
int distances_to_a_section(void) { return 0; }
int branches(void) { return 0; }
#endif
