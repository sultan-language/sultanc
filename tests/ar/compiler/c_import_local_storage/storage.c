/* The objects of a block without an initializer hold nothing until they are
   written, those with one all it gives, zeros included, each time the block
   is entered. Each function returns 0, or the line that failed. */
#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)

struct record { int first, second, third; char name[20]; };

/* Leaves other bytes where the next function has its objects. */
__attribute__((noinline)) int leave_bytes(void) {
    volatile unsigned char used[8192];
    int i;
    for (i = 0; i < 8192; i++) used[i] = 0xAB;
    return used[17] != 0xAB;
}

__attribute__((noinline)) int initialized(int n) {
    int numbers[100] = {1, 2};
    struct record one = {.second = 5};
    struct record four[4] = {[2] = {7}};
    char text[64] = "hi";
    union { char narrow; long wide; } either = {3};
    int *literal = (int[6]){4};
    int i, total = 0;
    for (i = 2; i < 100; i++) total += numbers[i] != 0;
    for (i = 0; i < 20; i++) total += one.name[i] != 0;
    for (i = 2; i < 64; i++) total += text[i] != 0;
    for (i = 0; i < 4; i++) total += four[i].second != 0 || four[i].third != 0 || four[i].name[19] != 0;
    CHECK(total == 0);
    CHECK(numbers[0] == 1 && numbers[1] == 2 && text[1] == 'i' && four[2].first == 7 && four[3].first == 0);
    CHECK(one.first == 0 && one.second == 5 && one.third == 0 && either.narrow == 3);
    CHECK(literal[0] == 4 && literal[5] == 0);
    for (i = 0; i < n; i++) {
        int again[8] = {i};
        CHECK(again[0] == i && again[7] == 0);
        again[7] = 99;
    }
    return 0;
}

__attribute__((noinline)) long written(int n) {
    int numbers[4096];
    int i;
    long total = 0;
    for (i = 0; i < n; i++) numbers[i] = i;
    for (i = 0; i < n; i++) total += numbers[i];
    return total;
}

int written_objects(void) {
    CHECK(written(4096) == 8386560);
    CHECK(written(0) == 0);
    return 0;
}
