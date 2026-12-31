/* A weak symbol that no library has: its address is zero. */
extern int absent(void) __attribute__((weak));

int is_present(void) { return absent != 0; }
