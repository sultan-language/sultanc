/* Sections and symbols in the text of `asm` statements: data and code in other
   sections, the addresses of functions, objects and labels in data, and labels
   C reads by name. Each function returns 0, or the line that failed. */
#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)
#define ONCE __attribute__((noinline))

#if defined(__APPLE__)
#define SYM(name) "_" #name
#define CONSTANTS ".section __TEXT,__const\n"
#define DATA "__DATA,__data"
#elif defined(_WIN32)
#define SYM(name) #name
#define CONSTANTS ".section .rdata,\"dr\"\n"
#define DATA ".data"
#else
#define SYM(name) #name
#define CONSTANTS ".section .rodata\n"
#define DATA ".data"
#endif

#if defined(__x86_64__)
#define ADDRESS(to, name) "leaq " name "(%%rip), " to "\n"
#elif defined(__APPLE__)
#define ADDRESS(to, name) "adrp " to ", " name "@PAGE\nadd " to ", " to ", " name "@PAGEOFF\n"
#else
#define ADDRESS(to, name) "adrp " to ", " name "\nadd " to ", " to ", :lo12:" name "\n"
#endif

#if defined(__x86_64__) || defined(__aarch64__)

static long long object[4] = {100, 101, 102, 103};
static int twice(int x) { return x * 2; }

extern long long pushed_word;
extern long long zeros[2];
extern long long words_of_file[3];
extern int (*functions_of_file[2])(int);
extern int pick(int);

/* Data of the file alone, with the address of a C object. */
__asm__(".data\n"
        ".p2align 3\n"
        ".globl " SYM(words_of_file) "\n"
        SYM(words_of_file) ":\n"
        ".quad 1, 2\n"
        ".quad " SYM(object) "+16\n"
        ".text\n");

/* A function and the constants it reads, in the section of constants. */
__asm__(".globl " SYM(pick) "\n"
        SYM(pick) ":\n"
#if defined(_WIN32) && defined(__x86_64__)
        "movslq %ecx, %rax\n"
        "leaq numbers(%rip), %rdx\n"
        "movl (%rdx,%rax,4), %eax\n"
#elif defined(__x86_64__)
        "movslq %edi, %rax\n"
        "leaq numbers(%rip), %rdx\n"
        "movl (%rdx,%rax,4), %eax\n"
#elif defined(__APPLE__)
        "adrp x9, numbers@PAGE\n"
        "add x9, x9, numbers@PAGEOFF\n"
        "ldr w0, [x9, w0, sxtw #2]\n"
#else
        "adrp x9, numbers\n"
        "add x9, x9, :lo12:numbers\n"
        "ldr w0, [x9, w0, sxtw #2]\n"
#endif
        "ret\n"
        CONSTANTS
        ".p2align 2\n"
        "numbers: .long 10, 20, 30\n"
        ".text\n");

__asm__(".data\n"
        ".p2align 3\n"
        ".globl " SYM(functions_of_file) "\n"
        SYM(functions_of_file) ": .quad " SYM(pick) ", " SYM(twice) "\n"
        ".text\n");

ONCE int file_sections(void) {
    CHECK(words_of_file[0] == 1 && words_of_file[1] == 2);
    CHECK(words_of_file[2] == (long long)&object[2]);
    CHECK(pick(0) == 10 && pick(2) == 30);
    CHECK(functions_of_file[0](1) == 20 && functions_of_file[1](21) == 42);
    return 0;
}

ONCE int data_beside_code(void) {
    long long *found;
    __asm__(".pushsection " DATA "\n"
            ".p2align 3\n"
            ".globl " SYM(pushed_word) "\n"
            SYM(pushed_word) ": .quad 41\n"
            ".popsection\n"
            ADDRESS("%0", SYM(pushed_word))
            : "=r"(found));
    CHECK(found == &pushed_word && *found == 41);
    pushed_word = pushed_word + 1;
    CHECK(*found == 42);
    __asm__(".bss\n"
            ".p2align 3\n"
            ".globl " SYM(zeros) "\n"
            SYM(zeros) ": .zero 16\n"
            ".text\n");
    CHECK(zeros[0] == 0 && zeros[1] == 0);
    zeros[1] = 5;
    CHECK(zeros[1] == 5);
    return 0;
}

ONCE int addresses_in_data(void) {
    long long *table;
    int *places;
    char *code;
    __asm__(".pushsection " DATA "\n"
            ".p2align 3\n"
            "7: .quad " SYM(object) " + 8, " SYM(twice) ", %c1, %c2\n"
            ".popsection\n"
            ADDRESS("%0", "7b")
            : "=r"(table) : "i"(&object[3]), "i"("text"));
    CHECK(table[0] == (long long)&object[1]);
    CHECK(((int (*)(int))table[1])(8) == 16);
    CHECK(table[2] == (long long)&object[3]);
    CHECK(((const char *)table[3])[0] == 't' && ((const char *)table[3])[4] == 0);
    __asm__("1: nop\n"
            "2:\n"
            ".pushsection " DATA "\n"
            ".p2align 2\n"
            "3: .long 1b - ., 2b - 1b\n"
            ".popsection\n"
            ADDRESS("%0", "3b")
#if defined(__x86_64__)
            "leaq 1b(%%rip), %1\n"
            : "=&r"(places), "=&r"(code));
    CHECK(places[1] == 1);
#else
            "adr %1, 1b\n"
            : "=&r"(places), "=&r"(code));
    CHECK(places[1] == 4);
#endif
    CHECK((char *)places + places[0] == code);
    return 0;
}

ONCE int symbols_in_code(void) {
    long long *found;
    int result;
    __asm__(ADDRESS("%0", SYM(object)) : "=r"(found));
    CHECK(found == object);
#if defined(__x86_64__)
    __asm__("movq " SYM(object) "+8(%%rip), %0\n" : "=r"(found));
    CHECK((long long)found == 101);
    __asm__("movq %%rsp, %%rbx\n"
            "subq $192, %%rsp\n"
            "andq $-16, %%rsp\n"
            "movl $21, %%ecx\n"
            "movl $21, %%edi\n"
            "call " SYM(twice) "\n"
            "movq %%rbx, %%rsp\n"
            : "=a"(result) :
            : "rbx", "rcx", "rdx", "rsi", "rdi", "r8", "r9", "r10", "r11", "xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5",
              "xmm6", "xmm7", "xmm8", "xmm9", "xmm10", "xmm11", "xmm12", "xmm13", "xmm14", "xmm15", "memory", "cc");
#else
    __asm__("mov w0, #21\n"
            "bl " SYM(twice) "\n"
            "mov w19, w0\n"
            "mov %w0, w19\n"
            : "=r"(result) :
            : "x0", "x1", "x2", "x3", "x4", "x5", "x6", "x7", "x8", "x9", "x10", "x11", "x12", "x13", "x14", "x15", "x16",
              "x17", "x19", "x30", "v0", "v1", "v2", "v3", "v4", "v5", "v6", "v7", "v16", "v17", "v18", "v19", "v20", "v21",
              "v22", "v23", "v24", "v25", "v26", "v27", "v28", "v29", "v30", "v31", "memory", "cc");
#endif
    CHECK(result == 42);
#if defined(__aarch64__) && defined(__linux__) && !defined(__ANDROID__)
    __asm__("ldr %0, =object + 24\n" : "=r"(found));
    CHECK(found == &object[3]);
#endif
    return 0;
}

#if defined(__ELF__)
extern int (*const __start_hooks[])(int);
extern int (*const __stop_hooks[])(int);
extern long long kept_hidden, may_be_replaced;

#define HOOK(function) __asm__(".pushsection hooks, \"a\"\n.balign 8\n.quad %c0\n.popsection\n" : : "i"(function))

static int thrice(int x) { return x * 3; }

ONCE int elf_sections(void) {
    long long *found;
    HOOK(twice);
    HOOK(thrice);
    CHECK(__stop_hooks - __start_hooks == 2);
    CHECK(__start_hooks[0](7) == 14 && __start_hooks[1](7) == 21);
    /* Parts of a section, put together in the order of their numbers. */
    __asm__(".data 1\n"
            "5: .quad 3\n"
            ".data 0\n"
            ".p2align 3\n"
            "4: .quad 1\n"
            ".subsection 1\n"
            ".quad 4\n"
            ".previous\n"
            ".quad 2\n"
            ".text\n"
            ADDRESS("%0", "4b")
            : "=r"(found));
    CHECK(found[0] == 1 && found[1] == 2);
    /* What the text says of its symbols; a weak one nobody defines is null. */
    __asm__(".section .data.said, \"aw\", %%progbits\n"
            ".p2align 3\n"
            ".globl kept_hidden\n"
            ".hidden kept_hidden\n"
            ".type kept_hidden, %%object\n"
            "kept_hidden: .quad 6\n"
            ".size kept_hidden, . - kept_hidden\n"
            ".weak may_be_replaced\n"
            "may_be_replaced: .quad 8\n"
            ".weak missing_function\n"
            "6: .quad missing_function\n"
            ".previous\n"
            ADDRESS("%0", "6b")
            : "=r"(found));
    CHECK(kept_hidden == 6 && may_be_replaced == 8 && *found == 0);
    return 0;
}
#else
int elf_sections(void) { return 0; }
#endif

#else
int file_sections(void) { return 0; }
int data_beside_code(void) { return 0; }
int addresses_in_data(void) { return 0; }
int symbols_in_code(void) { return 0; }
int elf_sections(void) { return 0; }
#endif
