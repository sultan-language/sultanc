int wrong(int x) {
    __asm__("" : "+?"(x));
    return x;
}
