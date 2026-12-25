/* What the release after that has: a name of its own, and another meaning of `scale'. The former definition is kept,
 * under the node it was first offered by (compat/README.md). */
__attribute__((__visibility__("default"))) int later_name(void) { return 0; }
__attribute__((__visibility__("default"))) int scale(int x) { return 100 * x; }
__attribute__((__visibility__("default"))) int scale_1_8(int x) { return 10 * x; }
__asm__(".symver scale_1_8, scale@LIBOKRT_1.8, remove");
