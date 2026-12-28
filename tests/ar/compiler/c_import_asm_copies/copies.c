/* What a C file says of the copies of a function, and the sections and names
   its `asm` statements define, in an optimized program. */
typedef unsigned long long word;

__attribute__((noinline)) static int kept(int x) {
    __asm__(".pushsection .data\n.globl kept_word\nkept_word: .quad 5\n.popsection");
    extern word kept_word;
    return x + (int)kept_word;
}

/* No attribute: a second copy would define the name again. */
static int named(int x) {
    __asm__(".pushsection .data\nnamed_word: .quad 6\n.popsection");
    return x + 1;
}

int seen_outside(int x) {
    __asm__(".pushsection .data\nseen_word: .quad 7\n.popsection");
    return x + 2;
}

__attribute__((cold, __noinline__)) static int rare(int x) { return x * 3; }
static inline __attribute__((always_inline)) int often(int x) { return x * 2; }

int copies(int x) {
    return kept(x) + kept(x + 1) + named(x) + named(x + 1) + rare(x) + often(x);
}

/* Only the bounds of the section name it. A copy of the function would write
   the numbers again. */
extern const word __start_marks[], __stop_marks[];
__attribute__((noinline)) int marks(void) {
    __asm__(".pushsection marks, \"a\"\n.balign 8\n.quad 11, 22, 33\n.popsection");
    word sum = 0;
    for (const word *at = __start_marks; at < __stop_marks; at++) sum += *at;
    return (int)sum;
}
