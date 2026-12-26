/* Symbols and places as operands of instructions and as data: their addresses
   as constants, as displacements, through the global offset table and from the
   thread pointer, and the numbers the assembler makes of them. Each function
   returns 0, or the number of the first wrong result. */
int counter = 5;
int twice(int value) { return value * 2; }

#if defined(__x86_64__) && defined(__linux__)
static int table[4] = { 11, 22, 33, 44 };

/* An address as a constant, and with a base and an index. */
int constants(void) {
    unsigned long address, whole, difference;
    int item, stored;
    __asm__("movq $table, %0\n movabsq $table+4, %1" : "=r"(address), "=r"(whole));
    if (address != (unsigned long)table) return 1;
    if (whole != (unsigned long)&table[1]) return 2;
    __asm__("movl table(,%1,4), %0" : "=r"(item) : "r"(2L));
    if (item != 33) return 3;
    __asm__("movl table+4(%1,%2,4), %0" : "=r"(item) : "r"(0L), "r"(2L));
    if (item != 44) return 4;
    __asm__("movl counter, %0\n addl $1, counter\n movl counter(%%rip), %1" : "=r"(item), "=r"(stored) : : "memory", "cc");
    if (item != 5 || stored != 6 || counter != 6) return 5;
    __asm__("movq $table+8, %0\n subq $table, %0" : "=r"(difference) : : "cc");
    if (difference != 8) return 6;
    return 0;
}

/* The slot of the global offset table, and a call through it. */
int through_the_table(void) {
    int *address, value;
    __asm__("movq counter@GOTPCREL(%%rip), %0" : "=r"(address));
    if (address != &counter) return 1;
    __asm__("movq shared_word@GOTPCREL(%%rip), %0\n movl (%0), %1\n"
            ".pushsection .data\n.globl shared_word\nshared_word: .long 71\n.popsection" : "=&r"(address), "=r"(value));
    if (value != 71) return 2;
    __asm__("call .Lseven@PLT\n jmp 1f\n.Lseven: movl $7, %%eax\n ret\n1:" : "=a"(value) : : "cc");
    if (value != 7) return 3;
    return 0;
}

/* The distances of labels, `.`, and a place with a number added. */
int places(void) {
    unsigned long start, here;
    unsigned size;
    int result;
    __asm__("movl $2f-1f, %0\n jmp 2f\n1: .skip 300\n2:" : "=r"(size));
    if (size != 300) return 1;
    __asm__("3: leaq 3b(%%rip), %0\n movq $., %1" : "=r"(start), "=r"(here));
    if (here != start + 7) return 2;
    __asm__("xorl %0, %0\n jmp 4f+2\n4: .byte 0x0f, 0x0b\n movl $9, %0" : "=&r"(result) : : "cc");
    if (result != 9) return 3;
    __asm__("xorl %0, %0\n jmp .+4\n .byte 0x0f, 0x0b\n incl %0" : "=&r"(result) : : "cc");
    if (result != 1) return 4;
    return 0;
}

/* A thread-local object, from the thread pointer. */
int thread_local_word(void) {
    int first, second;
    long offset;
    __asm__(".pushsection .tdata,\"awT\",@progbits\n.p2align 2\nthread_word: .long 81\n.popsection\n"
            "movl %%fs:thread_word@TPOFF, %0\n"
            "movq thread_word@GOTTPOFF(%%rip), %2\n movl %%fs:(%2), %1" : "=&r"(first), "=&r"(second), "=&r"(offset));
    if (first != 81) return 1;
    if (second != 81) return 2;
    if (offset >= 0) return 3;
    return 0;
}

/* The same object through `__tls_get_addr`, in the module's block and through
   a descriptor: each sequence is the linker's to shorten. */
int thread_local_sequences(void) {
    int *general, *local, *described;
    const int *in_block;
    __asm__(".byte 0x66\n leaq thread_word@TLSGD(%%rip), %%rdi\n .word 0x6666\n rex64\n call __tls_get_addr@PLT"
            : "=a"(general) : : "rcx", "rdx", "rsi", "rdi", "r8", "r9", "r10", "r11", "cc", "memory");
    if (*general != 81) return 1;
    __asm__("leaq thread_word@TLSLD(%%rip), %%rdi\n call __tls_get_addr@PLT\n leaq thread_word@DTPOFF(%%rax), %0"
            : "=a"(local) : : "rcx", "rdx", "rsi", "rdi", "r8", "r9", "r10", "r11", "cc", "memory");
    if (local != general) return 2;
    __asm__("leaq thread_word@TLSDESC(%%rip), %%rax\n call *thread_word@TLSCALL(%%rax)\n addq %%fs:0, %%rax"
            : "=a"(described) : : "cc", "memory");
    if (described != general) return 3;
    __asm__("movq %%fs:0, %0\n addq thread_word@GOTTPOFF(%%rip), %0" : "=r"(described) : : "cc");
    if (described != general) return 4;
    __asm__("leaq 7f(%%rip), %0\n.pushsection .rodata\n.p2align 3\n7: .long thread_word@DTPOFF, 0\n.popsection" : "=r"(in_block));
    if (in_block[0] < 0 || in_block[0] > 4096) return 5;
    return 0;
}

/* Offsets from the global offset table, in code of any size. */
int from_the_table(void) {
    char *table_start, *slot;
    long offset, slot_offset, distance;
    __asm__("leaq _GLOBAL_OFFSET_TABLE_(%%rip), %0\n movabsq $counter@GOTOFF, %1\n movabsq $counter@GOT, %2"
            : "=r"(table_start), "=r"(offset), "=r"(slot_offset));
    if ((int *)(table_start + offset) != &counter) return 1;
    slot = table_start + slot_offset;
    if (*(int **)slot != &counter) return 2;
    __asm__("8: leaq 8b(%%rip), %0\n movabsq $_GLOBAL_OFFSET_TABLE_-8b, %1" : "=r"(slot), "=r"(distance));
    if (slot + distance != table_start) return 3;
    __asm__("movabsq $twice@PLTOFF, %0" : "=r"(offset));
    if (((int (*)(int))(table_start + offset))(21) != 42) return 4;
    return 0;
}

/* `@SIZE`, and the operators in data. */
int data_and_size(void) {
    unsigned size;
    const int *words;
    __asm__("movl $sized@SIZE, %0\n jmp 5f\nsized: .skip 24\n.size sized, .-sized\n5:" : "=r"(size));
    if (size != 24) return 1;
    __asm__("leaq 6f(%%rip), %0\n"
            ".pushsection .rodata\n.p2align 2\n6: .long sized@SIZE, counter@GOTPCREL+4\n.popsection" : "=r"(words));
    if (words[0] != 24) return 2;
    if (*(int **)((const char *)(words + 1) + words[1] - 4) != &counter) return 3;
    return 0;
}

/* A name of the object's own through the table: it is not the first thing of
   its section, and the number is added to the slot, not to the address. */
int own_name_through_the_table(void) {
    long value, second;
    __asm__(".pushsection .data\n.p2align 3\n.quad 9\nown_word: .quad 1234, 77\n.popsection\n"
            "movq own_word@GOTPCREL(%%rip), %0\n movq (%0), %0\n"
            "leaq 6f(%%rip), %1\n addq 6f(%%rip), %1\n movq 8(%1), %1\n movq (%1), %1\n"
            ".pushsection .rodata\n.p2align 3\n6: .long own_word@GOTPCREL-8, 0\n.popsection" : "=&r"(value), "=&r"(second) : : "cc");
    if (value != 1234) return 1;
    if (second != 1234) return 2;
    return 0;
}
#elif defined(__aarch64__) && defined(__linux__)
/* Halves of numbers and of addresses. */
int constants(void) {
    long number, negative;
    char *address;
    __asm__("movz %0, #:abs_g3:0x123456789abcdef0\n movk %0, #:abs_g2_nc:0x123456789abcdef0\n"
            "movk %0, #:abs_g1_nc:0x123456789abcdef0\n movk %0, #:abs_g0_nc:0x123456789abcdef0" : "=r"(number));
    if (number != 0x123456789abcdef0) return 1;
    __asm__("movz %0, #:abs_g1_s:-70000\n movk %0, #:abs_g0_nc:-70000" : "=r"(negative));
    if (negative != -70000) return 2;
    __asm__("movz %0, #:abs_g3:counter\n movk %0, #:abs_g2_nc:counter\n"
            "movk %0, #:abs_g1_nc:counter\n movk %0, #:abs_g0_nc:counter" : "=r"(address));
    if (address != (char *)&counter) return 3;
    __asm__("movz %0, #:abs_g2_s:counter\n movk %0, #:abs_g1_nc:counter\n movk %0, #:abs_g0_nc:counter" : "=r"(address));
    if (address != (char *)&counter) return 4;
    return 0;
}

int through_the_table(void) {
    int *first, *second, *third;
    int (*function)(int);
    __asm__("adrp %0, :got:counter\n ldr %0, [%0, #:got_lo12:counter]" : "=r"(first));
    if (first != &counter) return 1;
    __asm__("ldr %0, :got:counter" : "=r"(second));
    if (second != &counter) return 2;
    __asm__("adrp %0, _GLOBAL_OFFSET_TABLE_\n ldr %0, [%0, #:gotpage_lo15:counter]" : "=r"(third));
    if (third != &counter) return 3;
    __asm__("adrp %0, :got:twice\n ldr %0, [%0, #:got_lo12:twice]" : "=r"(function));
    if (function(21) != 42) return 4;
    return 0;
}

/* Distances from the instruction, in halves. */
int places(void) {
    char *here, *page;
    long distance;
    int value;
    __asm__("1: adr %0, 1b\n2: movz %1, #:prel_g3:counter\n movk %1, #:prel_g2_nc:counter+4\n"
            "movk %1, #:prel_g1_nc:counter+8\n movk %1, #:prel_g0_nc:counter+12" : "=&r"(here), "=&r"(distance));
    if (here + 4 + distance != (char *)&counter) return 1;
    __asm__("adrp %0, :pg_hi21_nc:counter\n ldr %w1, [%0, #:lo12:counter]" : "=&r"(page), "=&r"(value));
    if (value != counter) return 2;
    return 0;
}

int thread_local_word(void) {
    int first, second, third, fourth;
    long offset;
    __asm__(".pushsection .tdata,\"awT\",@progbits\n.p2align 2\nthread_word: .long 81\n.popsection\n"
            "mrs %1, tpidr_el0\n add %1, %1, #:tprel_hi12:thread_word\n ldr %w0, [%1, #:tprel_lo12_nc:thread_word]"
            : "=&r"(first), "=&r"(offset));
    if (first != 81) return 1;
    __asm__("mrs %1, tpidr_el0\n add %1, %1, #:tprel_hi12:thread_word\n add %1, %1, #:tprel_lo12_nc:thread_word\n ldr %w0, [%1]"
            : "=&r"(second), "=&r"(offset));
    if (second != 81) return 2;
    __asm__("movz %1, #:tprel_g1:thread_word\n movk %1, #:tprel_g0_nc:thread_word\n mrs x9, tpidr_el0\n ldr %w0, [x9, %1]"
            : "=&r"(third), "=&r"(offset) : : "x9");
    if (third != 81) return 3;
    __asm__("adrp %1, :gottprel:thread_word\n ldr %1, [%1, #:gottprel_lo12:thread_word]\n mrs x9, tpidr_el0\n ldr %w0, [x9, %1]"
            : "=&r"(fourth), "=&r"(offset) : : "x9");
    if (fourth != 81) return 4;
    return 0;
}

int thread_local_sequences(void) {
    int *described;
    __asm__("adrp x0, :tlsdesc:thread_word\n ldr x1, [x0, #:tlsdesc_lo12:thread_word]\n add x0, x0, #:tlsdesc_lo12:thread_word\n"
            ".tlsdesccall thread_word\n blr x1\n mrs x1, tpidr_el0\n add %0, x1, x0"
            : "=r"(described) : : "x0", "x1", "x30", "cc");
    if (*described != 81) return 1;
    return 0;
}

int from_the_table(void) { return 0; }
int data_and_size(void) { return 0; }

int own_name_through_the_table(void) { return 0; }
#else
int own_name_through_the_table(void) { return 0; }
int constants(void) { return 0; }
int through_the_table(void) { return 0; }
int places(void) { return 0; }
int thread_local_word(void) { return 0; }
int thread_local_sequences(void) { return 0; }
int from_the_table(void) { return 0; }
int data_and_size(void) { return 0; }
#endif
