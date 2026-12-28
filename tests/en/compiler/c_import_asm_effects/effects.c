/* What an `asm` says of memory: without "memory" only its operands change,
   and without `volatile` it is there for its outputs alone. */
#if defined(__x86_64__)
#define ADD_ONE "addl $1, %0"
#define LOAD "movl %1, %0"
#else
#define ADD_ONE "ldr w9, %0\n\tadd w9, w9, #1\n\tstr w9, %0"
#define LOAD "ldr %w0, %1"
#endif

struct pair { int first, second; };

static int copy(int value) {
    int result = 77;
#if defined(__x86_64__)
    __asm__("movl %1, %0" : "=r"(result) : "r"(value));
#else
    __asm__("mov %w0, %w1" : "=r"(result) : "r"(value));
#endif
    return result;
}

int effects_memory_operand(void) {
    struct pair p = {1, 10};
    int before = p.first;
#if defined(__x86_64__)
    __asm__(ADD_ONE : "+m"(p.first) : : "cc");
#else
    __asm__(ADD_ONE : "+m"(p.first) : : "w9");
#endif
    return before == 1 && p.first == 2 && p.second == 10;
}

int effects_memory_input(void) {
    int value = 3, seen, again;
    __asm__(LOAD : "=r"(seen) : "m"(value));
    value = 8;
    __asm__(LOAD : "=r"(again) : "m"(value));
    return seen == 3 && again == 8;
}

int effects_unread(int *place) {
    int before = *place;
    copy(before);
    return *place == before && copy(before) == before;
}

int effects_clobber(int *place) {
    int before = *place;
#if defined(__x86_64__)
    __asm__ __volatile__("addl $1, (%0)" : : "r"(place) : "memory", "cc");
#else
    __asm__ __volatile__("ldr w9, [%0]\n\tadd w9, w9, #1\n\tstr w9, [%0]" : : "r"(place) : "memory", "w9");
#endif
    return *place == before + 1;
}

int effects_loop(const int *values, int count) {
    int sum = 0;
    for (int i = 0; i < count; i++) {
        __asm__ __volatile__("nop");
        sum += values[i] + copy(values[0]);
    }
    return sum;
}

int effects_all(void) {
    int word = 4;
    int values[4] = {1, 2, 3, 4};
    if (!effects_memory_operand()) return 1;
    if (!effects_memory_input()) return 2;
    if (!effects_unread(&word)) return 3;
    if (!effects_clobber(&word) || word != 5) return 4;
    if (effects_loop(values, 4) != 14) return 5;
    return 0;
}
