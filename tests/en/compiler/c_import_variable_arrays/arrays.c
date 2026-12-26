/* Variable length arrays and pointers to them (C17 6.7.6.2). Each function
   returns 0, or the line that failed. */
#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)

static int trace(int n, int (*m)[n]) { int i, t = 0; for (i = 0; i < n; i++) t += m[i][i]; return t; }
static int cell(int rows, int columns, int table[rows][columns], int r, int c) { return table[r][c]; }

int array_dimensions(void) {
    int n = 3, m = 4, i, j;
    int a[n][m + 1];
    CHECK(sizeof a == 60 && sizeof a[0] == 20);
    n = 9;
    CHECK(sizeof a == 60);
    for (i = 0; i < 3; i++) for (j = 0; j < 5; j++) a[i][j] = i * 10 + j;
    CHECK(a[2][4] == 24 && *(*(a + 1) + 3) == 13);
    CHECK(cell(3, 5, a, 1, 4) == 14);
    CHECK(&a[2] - &a[0] == 2 && (char *)&a[1] - (char *)a == 20);
    return 0;
}

int array_types(void) {
    int n = 4, i;
    typedef int row[n];
    n = 2;
    row r;
    CHECK(sizeof r == 16 && sizeof(row) == 16);
    int square[3][3] = { { 1, 2, 3 }, { 4, 5, 6 }, { 7, 8, 9 } };
    CHECK(trace(3, square) == 15);
    int (*p)[3] = square;
    p++;
    CHECK((*p)[1] == 5 && p[1][2] == 9);
    for (i = 1; i < 5; i++) { char s[i * 2]; s[i * 2 - 1] = (char)i; CHECK(sizeof s == (unsigned)i * 2 && s[i * 2 - 1] == i); }
    int calls = 0;
    CHECK(sizeof(int[++calls + 1]) == 8 && calls == 1);
    return 0;
}
