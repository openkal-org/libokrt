#include <stdlib.h>
#include <string.h>

__attribute__((__visibility__("default"))) char* twice(const char* word)
{
	const size_t n = strlen(word);
	char* const all = malloc(2 * n + 1);
	if (!all) return 0;
	memcpy(all, word, n);
	memcpy(all + n, word, n + 1);
	return all;
}

/* The library's own allocator's, and nobody else's. */
__attribute__((__visibility__("default"))) void twice_free(char* p) { free(p); }
