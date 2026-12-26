/* Directives of the assembler in the text of `asm`, and functions without an
   entry or an exit of the compiler's (`naked`). Each function returns 0, or
   the line that failed. */
#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)

/* Common symbols, and data with lengths the assembler finds. */
__asm__(".comm shared_words,16,16\n"
        ".data\n"
        ".p2align 3\n"
        ".globl lengths, placed, placed_end\n"
        "lengths:\n"
        ".uleb128 lengths_end - lengths_start\n"
        ".sleb128 lengths_start - lengths_end\n"
        "lengths_start: .zero 200\n"
        "lengths_end: .byte 7\n"
        ".p2align 3\n"
        "placed: .byte 1\n"
        ".org placed + 16, 0x5a\n"
        "placed_end: .byte 2\n"
        ".text\n");

extern int shared_words[4];
extern unsigned char lengths[], placed[], placed_end[];

/* The offsets of a structure, which take no room. */
__asm__(".struct 4\n"
        "field_a: .long 0\n"
        "field_b: .zero 12\n"
        "field_c:\n"
        ".data\n"
        ".p2align 2\n"
        ".globl offsets\n"
        "offsets: .long field_a, field_b, field_c\n"
        ".text\n");
extern int offsets[3];

/* The words of a file, and the bytes of another. */
__asm__(".data\n"
        ".p2align 2\n"
        ".include \"words.s\"\n"
        ".globl some_bytes\n"
        "some_bytes: .incbin \"eight.txt\", 2, 3\n"
        ".byte 0\n"
        ".text\n");
extern int included_words[4];
extern char some_bytes[];

/* A weak reference to nothing is zero, and a group holds its section. */
__asm__(".weakref maybe, not_defined_anywhere\n"
        ".data\n"
        ".p2align 3\n"
        ".globl maybe_address\n"
        "maybe_address: .quad maybe\n"
        ".section .data.grouped,\"awG\",%progbits,grouped_word,comdat\n"
        ".weak grouped_word\n"
        ".p2align 3\n"
        "grouped_word: .quad 77\n"
        ".text\n");
extern unsigned long long maybe_address, grouped_word;

static int data_directives(void)
{
    CHECK(((unsigned long long)shared_words & 15) == 0);
    shared_words[3] = 5;
    CHECK(shared_words[0] == 0 && shared_words[3] == 5);
    CHECK(lengths[0] == 0xc8 && lengths[1] == 0x01);
    CHECK(lengths[2] == 0xb8 && lengths[3] == 0x7e);
    CHECK(lengths[4 + 200] == 7);
    CHECK(placed[0] == 1 && placed[1] == 0x5a && placed[15] == 0x5a);
    CHECK(placed_end == placed + 16 && placed_end[0] == 2);
    CHECK(offsets[0] == 4 && offsets[1] == 8 && offsets[2] == 20);
    CHECK(included_words[0] == 21 && included_words[1] == 22);
    CHECK(included_words[2] == 0x64636261 && included_words[3] == 0x68676665);
    CHECK(some_bytes[0] == 'c' && some_bytes[2] == 'e' && some_bytes[3] == 0);
    CHECK(maybe_address == 0);
    CHECK(grouped_word == 77);
    return 0;
}

#if defined(__x86_64__)
__attribute__((naked)) static int bare_sum(int a, int b)
{
    __asm__("leal (%rdi,%rsi), %eax\n"
            "ret");
}

static int code_directives(void)
{
    int kept = 0;
    CHECK(bare_sum(30, 12) == 42);
    /* The bytes of an instruction, by its parts. */
    __asm__(".insn 0x8b, %1, %0" : "=r"(kept) : "r"(19));
    CHECK(kept == 19);
    __asm__(".bundle_align_mode 4\n"
            "movl $1, %0\n"
            ".bundle_lock\n"
            "addl $2, %0\n"
            "addl $3, %0\n"
            ".bundle_unlock\n"
            ".bundle_align_mode 0" : "=&r"(kept) : : "cc");
    CHECK(kept == 6);
    return 0;
}
#else
static int code_directives(void)
{
    long kept = 0;
    __asm__("total .req x9\n"
            "mov total, #40\n"
            "add %0, total, #2\n"
            ".unreq total" : "=r"(kept) : : "x9");
    CHECK(kept == 42);
    return 0;
}
#endif

int directives(void)
{
    int line = data_directives();
    return line ? line : code_directives();
}
