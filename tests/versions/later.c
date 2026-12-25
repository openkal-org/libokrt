/* A release of the library that is later than this one, as far as `needs-later.c' uses it. */
__attribute__((__visibility__("default"))) int okrt_main(int (*program)(int, char**, char**)) { return program(0, 0, 0); }
__attribute__((__visibility__("default"))) int later_name(void) { return 0; }
