/* The run-time's allocator behind a mark of the program's own, so that a block of one that reaches the other's
 * `free' is seen. It is called before the program's initialisers have run. */
#include <dlfcn.h>
#include <malloc.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "own.h"

#define MARK 0x6f6b72742d6d656dull

struct head { void* block; size_t size; uint64_t mark; uint64_t reserved; };

long own_given, own_taken, own_foreign;
#define COUNT(what) __atomic_add_fetch(&(what), 1, __ATOMIC_RELAXED)

static struct head* head_of(const void* p) { return (struct head*)p - 1; }
int own_block(const void* p) { return head_of(p)->mark == MARK; }

void* aligned_alloc(size_t align, size_t size)
{
	void* (*const next)(size_t) = (void* (*)(size_t))dlsym(RTLD_NEXT, "malloc");
	if (align < 16) align = 16;
	char* const block = next(size + align + sizeof(struct head));
	if (!block) return 0;
	void* const p = (void*)(((uintptr_t)block + sizeof(struct head) + align - 1) & ~(uintptr_t)(align - 1));
	*head_of(p) = (struct head){ block, size, MARK, 0 };
	COUNT(own_given);
	return p;
}

void* malloc(size_t size) { return aligned_alloc(16, size); }

void free(void* p)
{
	if (!p) return;
	struct head* const h = head_of(p);
	if (h->mark != MARK) { COUNT(own_foreign); return; }
	h->mark = 0;
	COUNT(own_taken);
	((void (*)(void*))dlsym(RTLD_NEXT, "free"))(h->block);
}

void* calloc(size_t n, size_t size)
{
	void* const p = malloc(n * size);
	return p ? memset(p, 0, n * size) : 0;
}

void* realloc(void* p, size_t size)
{
	if (!p) return malloc(size);
	void* const other = malloc(size);
	if (!other) return 0;
	memcpy(other, p, head_of(p)->size < size ? head_of(p)->size : size);
	free(p);
	return other;
}

size_t malloc_usable_size(void* p) { return p ? head_of(p)->size : 0; }
