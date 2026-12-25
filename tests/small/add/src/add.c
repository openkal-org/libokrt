#include <string.h>

__attribute__((__visibility__("default"))) int add(int a, int b)
{
	int of[2] = { a, b }, copy[2];
	memcpy(copy, of, sizeof of);
	return copy[0] + copy[1];
}
