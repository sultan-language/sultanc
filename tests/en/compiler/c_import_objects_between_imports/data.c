struct point { int x; int y; };
long table[3] = {1, 2, 3};
struct point origin = {4, 5};
__int128 big = (__int128)3 << 80;
long counter = 9;
_Thread_local long per_thread = 20;
long read_counter(void) { return counter; }
long read_per_thread(void) { return per_thread; }
