/* A table of addresses that threads are the first to read. */
#define W4(a) a "0", a "1", a "2", a "3"
#define W16(a) W4(a "0"), W4(a "1"), W4(a "2"), W4(a "3")
#define W64(a) W16(a "0"), W16(a "1"), W16(a "2"), W16(a "3")
#define W256(a) W64(a "0"), W64(a "1"), W64(a "2"), W64(a "3")
static const char *const words[] = {W256("a"), W256("b"), W256("c"), W256("d"), W256("e"), W256("f"), W256("g"), W256("h")};

/* The words' first letters added up: 256 * (97 + ... + 104) = 205824. */
int read_words(void) {
    int sum = 0;
    for (int i = 0; i < 2048; i++) sum += words[2047 - i] ? words[2047 - i][0] : 0;
    return sum;
}
