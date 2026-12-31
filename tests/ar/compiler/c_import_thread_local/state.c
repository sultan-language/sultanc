/* Thread-local variables whose addresses are used on both sides of a call,
   and several of them at once. */
static _Thread_local int first = 7;
static _Thread_local int second = 5;
_Thread_local int shared_count;

__attribute__((noinline)) int add(int a, int b) { shared_count++; return a + b; }

int across_call(void) {
    int before = first;
    int sum = add(before, 3);
    first = sum;
    return add(first, before);
}

int two_at_once(int n) {
    for (int i = 0; i < n; i++) {
        int old = first;
        first = second;
        second = add(old, i);
    }
    return first * 100 + second;
}

int *address_of_first(void) { int *p = &first; add(1, 2); *p = 20; return p; }

int calls(void) { return shared_count; }
