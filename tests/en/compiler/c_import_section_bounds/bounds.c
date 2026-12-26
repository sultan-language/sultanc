// Arrays of unknown length that name the two ends of one table: with nothing
// in it, both are one address.
typedef void (*constructor)(int, char **, char **);
extern constructor __init_array_start[], __init_array_end[];

int bounds_equal(void) { return __init_array_start == __init_array_end; }

int constructors(void) {
    int count = 0;
    for (constructor *p = __init_array_start; p != __init_array_end; p++) count++;
    return count;
}
