/* The kit's start runs the constructor, then main: 42. */
static int value;
__attribute__((constructor)) static void start(void) { value += 40; }
int main(int count, char **names) { return value + count + (names[0] != 0); }
