/* `asm` statements: values in registers and memory, constants, named and tied
   operands, conditions, clobbers, labels, floating-point values. Each function
   returns 0, or the line that failed. */
#include <stdint.h>

#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)

static int counter;

/* Same on every target: nothing but an order for memory. */
int asm_barriers(void) {
    int before = 5;
    counter = before;
    __asm__ __volatile__("" ::: "memory");
    CHECK(counter == 5);
    __asm__("" : "+r"(before));
    CHECK(before == 5);
    return 0;
}

#if defined(__x86_64__)

static inline uint64_t add(uint64_t a, uint64_t b) {
    __asm__("addq %1, %0" : "+r"(a) : "r"(b) : "cc");
    return a;
}

int asm_registers(void) {
    uint32_t swapped;
    CHECK(add(40, 2) == 42);
    __asm__("bswapl %0" : "=r"(swapped) : "0"(0x01020304u));
    CHECK(swapped == 0x04030201u);

    uint32_t low, high;
    __asm__("mull %3" : "=a"(low), "=d"(high) : "a"(0x80000000u), "r"(6u) : "cc");
    CHECK(low == 0 && high == 3);

    uint64_t sum;
    __asm__("leaq %c[offset](%[base], %[index], 4), %[sum]"
            : [sum] "=r"(sum) : [base] "r"((uint64_t)100), [index] "r"((uint64_t)5), [offset] "i"(7));
    CHECK(sum == 127);

    register uint64_t fixed __asm__("r10") = 9;
    __asm__("incq %%r10" : "+r"(fixed) : : "cc");
    CHECK(fixed == 10);

    uint8_t byte;
    __asm__("movb %b1, %0" : "=q"(byte) : "r"(0x1234));
    CHECK(byte == 0x34);
    return 0;
}

int asm_memory(void) {
    int value = 10, old = 5, list[4] = { 1, 2, 3, 4 };
    __asm__ __volatile__("lock; xaddl %0, %1" : "+r"(old), "+m"(value) : : "memory", "cc");
    CHECK(old == 10 && value == 15);
    __asm__("movl %1, %0" : "=r"(old) : "m"(list[2]));
    CHECK(old == 3);
    __asm__("movl $77, 4(%0)" : : "r"(list) : "memory");
    CHECK(list[1] == 77 && list[0] == 1 && list[2] == 3);
    return 0;
}

int asm_control(void) {
    int count = 6, total = 0;
    __asm__("1:\n\taddl %1, %0\n\tdecl %1\n\tjnz 1b\n" : "+r"(total), "+r"(count) : : "cc");
    CHECK(total == 21 && count == 0);
    _Bool equal, below;
    __asm__("cmpl %3, %2" : "=@ccz"(equal), "=@ccb"(below) : "r"(4), "r"(4));
    CHECK(equal && !below);
    uint32_t a = 0, b, c, d;
    __asm__ __volatile__("cpuid" : "+a"(a), "=b"(b), "=c"(c), "=d"(d));
    CHECK(a >= 1 && (b | c | d) != 0);
    return 0;
}

int asm_floats(void) {
    double x = 2.25, root;
    float half = 0.5f;
    __asm__("sqrtsd %1, %0" : "=x"(root) : "x"(x));
    CHECK(root == 1.5);
    __asm__("addss %1, %0" : "+x"(half) : "m"(half));
    CHECK(half == 1.0f);
    return 0;
}

#elif defined(__aarch64__)

static inline uint64_t add(uint64_t a, uint64_t b) {
    __asm__("add %0, %0, %1" : "+r"(a) : "r"(b));
    return a;
}

int asm_registers(void) {
    uint32_t swapped;
    CHECK(add(40, 2) == 42);
    __asm__("rev %w0, %w1" : "=r"(swapped) : "r"(0x01020304u));
    CHECK(swapped == 0x04030201u);

    uint64_t sum;
    __asm__("add %[sum], %[base], %[index], lsl #2\n\tadd %[sum], %[sum], %[offset]"
            : [sum] "=&r"(sum) : [base] "r"((uint64_t)100), [index] "r"((uint64_t)5), [offset] "I"(7));
    CHECK(sum == 127);

    register uint64_t fixed __asm__("x10") = 9;
    __asm__("add x10, x10, #1" : "+r"(fixed));
    CHECK(fixed == 10);

    uint64_t zero;
    __asm__("mov %0, %x1" : "=r"(zero) : "rZ"(0));
    CHECK(zero == 0);
    return 0;
}

int asm_memory(void) {
    int value = 10, old, list[4] = { 1, 2, 3, 4 };
    uint32_t next, failed;
    __asm__ __volatile__("1:\tldxr %w0, %3\n\tadd %w1, %w0, #5\n\tstxr %w2, %w1, %3\n\tcbnz %w2, 1b"
            : "=&r"(old), "=&r"(next), "=&r"(failed), "+Q"(value) : : "memory", "cc");
    CHECK(old == 10 && value == 15 && failed == 0);
    __asm__("ldr %w0, %1" : "=r"(old) : "m"(list[2]));
    CHECK(old == 3);
    __asm__("str %w1, [%0, #4]" : : "r"(list), "r"(77) : "memory");
    CHECK(list[1] == 77 && list[0] == 1 && list[2] == 3);
    return 0;
}

int asm_control(void) {
    int count = 6, total = 0;
    __asm__("1:\n\tadd %w0, %w0, %w1\n\tsubs %w1, %w1, #1\n\tb.ne 1b\n" : "+r"(total), "+r"(count) : : "cc");
    CHECK(total == 21 && count == 0);
    _Bool equal, below;
    __asm__("cmp %w2, %w3" : "=@cceq"(equal), "=@cclo"(below) : "r"(4), "r"(4));
    CHECK(equal && !below);
    __asm__ __volatile__("dmb ish" : : : "memory");
    __asm__ __volatile__("yield");
    return 0;
}

int asm_floats(void) {
    double x = 2.25, root;
    float half = 0.5f;
    __asm__("fsqrt %d0, %d1" : "=w"(root) : "w"(x));
    CHECK(root == 1.5);
    __asm__("fadd %s0, %s0, %s1" : "+w"(half) : "w"(half));
    CHECK(half == 1.0f);
    return 0;
}

#endif
