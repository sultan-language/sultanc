/* Statement expressions with statements of their own, in functions with goto. */

typedef struct { int *category[2]; } locale;
static int one = 1;
static locale global = { { &one, 0 } };
static locale *current;

#define LOCALE (*({ if (!current) { current = &global; } &current; }))

static int add3(int a, int b, int c) { return a * 100 + b * 10 + c; }
static int half(int a) { return a / 2; }

/* An `if` whose condition has an `if`, and a value chosen by it. */
static int chosen(int c) {
    if (!c) {
        if ((!!LOCALE->category[0] ? 4 : 1) == 1) return 7;
        if (c > 5) goto bad;
        c++;
    }
    return c;
bad:
    return -1;
}

/* The operands before it keep their values; the ones after it follow it. */
static int operands(int n) {
    if (n < 0) goto out;
    return add3(half(n), ({ int s = 0; for (int k = 0; k < n; k++) { if (k == 1) continue; s += k; } s; }), half(n + 2));
out:
    return -1;
}

/* In `&&`, `||` and `?:`, only when its side is evaluated. */
static int sides(int n) {
    int seen = 0;
    if (n == 9) goto out;
    int a = n && ({ if (n > 1) seen += 1; else seen += 2; n > 1; });
    int b = n || ({ while (seen < 40) seen += 10; seen; });
    int c = n > 1 ? ({ switch (n) { case 2: seen += 100; break; default: seen += 200; } 1; }) : ({ do { seen++; } while (seen % 5); 0; });
    return seen * 1000 + a * 100 + b * 10 + c;
out:
    return -1;
}

/* A goto, a break, a continue and a return leave it. */
static int leaves(int n) {
    int r = 0;
    for (int i = 0; i < 6; i++) {
        r += ({ if (i == 1) continue; if (i == n) break; if (n == 40) return 40; if (n == 41 && i == 2) goto out; i; });
    }
    while (n == 50) {
        r += ({ switch (r) { case 14: r = 3; continue; case 3: n = 1; } r; });
    }
    return r;
out:
    return r + 1000;
}

/* A goto through the loops and the switch it has. */
static int far(int n) {
    int steps = 0;
again:
    steps++;
    int v = add3(steps, ({
        int found = 0;
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                switch (i * 4 + j) {
                case 6: if (steps < n) goto again; found = i + j; break;
                case 9: if (n == 5) goto out; continue;
                default: found += 0;
                }
                if (found == 3 && n == 7) goto out;
            }
        }
        found;
    }), 1);
    return v;
out:
    return steps + 5000;
}

/* One inside another, and one with a label. */
static int nested(int n) {
    if (n > 90) goto out;
    int v = ({ int a = ({ if (n > 2) goto out; n + 1; }); if (a == 2) goto out; a * 2; });
    int w = ({ int k = 0; more: k++; if (k < v) goto more; k; });
    return v * 10 + w;
out:
    return -n;
}

int statement_expressions(void) {
    if (chosen(0) != 1 || chosen(3) != 3) return 1;
    if (operands(4) != 253 || operands(-1) != -1) return 2;
    if (sides(0) != 45010 || sides(1) != 5010 || sides(2) != 101111 || sides(3) != 201111) return 3;
    if (leaves(3) != 2 || leaves(9) != 14 || leaves(40) != 40 || leaves(41) != 1000 || leaves(50) != 6) return 4;
    if (far(1) != 131 || far(3) != 331 || far(5) != 5005 || far(7) != 5007) return 5;
    if (nested(0) != 22 || nested(1) != -1 || nested(2) != 66 || nested(3) != -3) return 6;
    return 42;
}
