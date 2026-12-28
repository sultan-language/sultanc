struct pair { int a, b; };

int of_record(struct pair p) {
    switch (p) { case 1: return 2; default: return 3; }
}

int of_double(double d) {
    switch (d) { case 1: return 2; }
    return 1;
}

int of_complex(double _Complex z) {
    switch (z) { case 1: return 2; }
    return 1;
}
