/* Images that carry what they use of the library, each its own (docs/abi.md; design 2026-12-25, V11): one that
 * uses none of its state, one that allocates. */
#include <dlfcn.h>
#include <stdio.h>
#include <string.h>

static int g_failures;

static void check(int held, const char* what)
{
	printf("  %s %s\n", held ? "ok  " : "FAIL", what);
	fflush(stdout);
	if (!held) ++g_failures;
}

int main(void)
{
	void* const sum = dlopen("libadd.okso", RTLD_NOW);
	int (*const add)(int, int) = sum ? (int (*)(int, int))dlsym(sum, "add") : 0;
	check(add && add(40, 2) == 42, "an image that uses nothing of the library's state");
	void* const words = dlopen("libwords.okso", RTLD_NOW);
	char* (*const twice)(const char*) = words ? (char* (*)(const char*))dlsym(words, "twice") : 0;
	void (*const done)(char*) = words ? (void (*)(char*))dlsym(words, "twice_free") : 0;
	char* const said = twice ? twice("okrt") : 0;
	check(said && !strcmp(said, "okrtokrt"), "an image that allocates, with an allocator of its own");
	if (done) done(said);
	check(words && !dlclose(words) && !dlclose(sum), "both are closed");
	check(!dlopen("libwords.okso", RTLD_NOW | RTLD_NOLOAD), "and gone");
	printf("-- failures: %d --\n", g_failures);
	return g_failures != 0;
}
