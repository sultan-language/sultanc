int scale(int value);
double average(const double *numbers, unsigned long count);

int scaled_sum(int first, int second) { return scale(first) + scale(second); }
int average_is(double expected)
{
    double numbers[4] = {1.0, 2.0, 3.0, 6.0};
    int (*by_address)(int) = scale;

    return average(numbers, 4) == expected && by_address(5) == scale(5);
}
