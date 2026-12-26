/* The start of the program reads the section before any code runs. */
static int number;
__attribute__((section(".init_array"), used)) static int *const entry = &number;
