/* What parameters.c declares with a transparent union. */
int first_of(const int *p, int n) { return p == 0 ? -1 : p[0] + n; }
