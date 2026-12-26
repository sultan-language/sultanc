int missing(int x) {
#if defined(__x86_64__)
    __asm__("incl %3" : "+r"(x));
#else
    __asm__("add %w3, %w3, #1" : "+r"(x));
#endif
    return x;
}
