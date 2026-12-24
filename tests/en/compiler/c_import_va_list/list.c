#include <stdarg.h>

static int sum(int count, va_list list) {
    int total = 0;
    while (count-- > 0) total += va_arg(list, int);
    return total;
}

/* Reads a copy: the caller's list is not moved. */
static double mixed(const char *format, va_list list) {
    double total = 0;
    va_list copy;
    va_copy(copy, list);
    for (; *format; format++) {
        if (*format == 'd') total += va_arg(copy, double);
        else if (*format == 'l') total += va_arg(copy, long long);
        else total += va_arg(copy, int);
    }
    va_end(copy);
    return total;
}

static int through(int count, va_list list) { return sum(count, list); }

static int next(va_list *list) { return va_arg(*list, int); }

static int add(int count, ...) {
    va_list list;
    va_start(list, count);
    int result = through(count, list);
    va_end(list);
    return result;
}

static double add_mixed(const char *format, ...) {
    va_list list;
    va_start(list, format);
    double result = mixed(format, list);
    result += mixed(format, list);
    va_end(list);
    return result;
}

static int digits(int count, ...) {
    va_list list;
    va_start(list, count);
    int result = 0;
    while (count-- > 0) result = result * 10 + next(&list);
    va_end(list);
    return result;
}

typedef int (*reader)(int, va_list);

static int indirect(reader read, int count, ...) {
    va_list list;
    va_start(list, count);
    int result = read(count, list);
    va_end(list);
    return result;
}

int check_lists(void) {
    if (add(3, 1, 2, 3) != 6) return 1;
    if (add(12, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1) != 12) return 2;
    if (add_mixed("idl", 1, 2.5, 4LL) != 15.0) return 3;
    if (digits(3, 4, 7, 2) != 472) return 4;
    if (indirect(sum, 2, 5, 6) != 11) return 5;
    return 0;
}
