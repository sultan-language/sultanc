/* Spellings C allows. */
#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)
#define JOIN\
ED 5
#define ADD(x) \
    (x + \
     1)

struct token { const char *str; int module, let, match; };
static const char *text = "ab\
cd";
static const int mode = sizeof(void *) == 8 ? 64 : 32;

in\
t first_name(int x) { return x + 1; } // a comment \
   that goes on: return 0; }
/* Two names of one C library function. */
#define TEXT_(x) #x
#define TEXT(x) TEXT_(x)
long distance(long x) __asm__(TEXT(__USER_LABEL_PREFIX__) "labs");
long magnitude(long x) __asm__(TEXT(__USER_LABEL_PREFIX__) "labs");

int spellings(int one) {
    int cells[4] = { 0 }, index = 2;
    struct token t = { .str = text, .module = 3, .let = 4, .match = 5 };
    index[cells] = 9;
    CHECK(cells[2] == 9 && t.str[2] == 'c' && t.str[4] == 0 && t.module + t.let + t.match == 12);
    CHECK(JOINED == 5 && ADD(1\
2) == 13 && mode == (int)sizeof(long long) * 8);
    CHECK(__LINE__ == 30 && first_name(one) == 2 && distance(-one) == 1 && magnitude(-5) == 5);
    return 0;
}
