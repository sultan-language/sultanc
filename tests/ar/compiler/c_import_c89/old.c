/* C as compilers accepted it before C99 (C90 6.3.2.2, 6.5.2): a call declares
   its function, a declaration without a type is an int, and parameters are
   declared after the list. */
add(a, b) int a; char b; { return a + b; }

static table[3] = { 1, 2, 3 };

old_style() {
    register i, sum = 0;
    for (i = 0; i < 3; i++) sum += table[i];
    return sum == 6 && add(1, 2) == 3 && later(4) == 8 ? 0 : 1;
}

later(x) { return x * 2; }
