int one_value(int x) {
    switch (x) { case 1: return 1; case 2: return 2; case 1: return 3; }
    return 0;
}

int in_a_range(unsigned x) {
    switch (x) { case 10 ... 20: return 1; case 0xffffffff: return 2; case 15: return 3; }
    return 0;
}

int as_the_switch_type(unsigned char x) {
    switch ((int)x) { case 'a': return 1; case 97: return 2; }
    return 0;
}

int two_defaults(int x) {
    switch (x) { default: return 1; case 4: switch (x) { default: return 2; } default: return 3; }
}

int wide(__int128 x) {
    switch (x) { case (__int128)1 << 70: return 1; case (__int128)1 << 70: return 2; }
    return 0;
}
