/* C code that names what a SultanC program defines
   (tests/runner/suites/objects.sn): a function by its C name, and the
   variable and the function of a .c file the program imports. */
extern int doubled(int value);
extern int kept_level;
extern int next_level(void);

int call_back(void) {
    int next;
    kept_level = 10;
    next = next_level();
    return doubled(16) + next - kept_level + 10;
}
