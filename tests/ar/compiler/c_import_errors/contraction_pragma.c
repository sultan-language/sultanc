double misplaced(double a, double b, double c) {
    a = a * b + c;
#pragma STDC FP_CONTRACT OFF
    return a;
}
