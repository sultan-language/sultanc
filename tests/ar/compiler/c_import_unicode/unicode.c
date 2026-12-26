/* C identifiers and literals beyond ASCII (C23 XID_Start/XID_Continue,
   universal character names, UTF-8 and UTF-16 literals). */
/* Bytes in a comment need not be UTF-8: caf�. */
#if 0
int skipped€ = 1; /* a group that is skipped is not tokenized */
#endif
int caf\u00e9 = 3;
int get(void) { return café + 39; }
int twice(int عدد) { return عدد * 2; }
int wide_length(void) {
    const unsigned short *u = u"a\U0001F600";
    int n = 0;
    while (u[n]) n++;
    return n;
}
int utf8_length(void) { return (int)sizeof(u8"é") - 1; }

/* Names SultanC does not have: `_` before a digit, and letters of another
   script, as a macro, a tag, a member and a function's own names. */
#define _1BIT 1
#define _2BITS 3
struct _3d { int _4x; int é; };
struct _3d make(void) {
    int _5y = 39 * _1BIT;
    struct _3d s = { _5y, _2BITS };
    return s;
}
int sum(struct _3d s) { return s._4x + s.é; }
