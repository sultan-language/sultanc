/* Another library: the settings of counter/ are not its own. */
int has_settings(void) {
#ifdef COUNTER_START
    return 1;
#else
    return 0;
#endif
}
