/* Built at test time with a section for each function: the link leaves out
   unused() and what only it needs (tests/runner/suites/cli.sn). */
int nowhere(int value);
int answer(void) { return 42; }
int unused(int value) { return nowhere(value); }
