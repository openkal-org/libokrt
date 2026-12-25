/* WHAT EACH IMAGE HOLDS ITSELF, WHETHER IT CARRIES THIS LIBRARY OR SHARES IT.
 *
 * A function to run at the end is registered for the image that asks, so that it runs where
 * that image is closed and is not called once its code has gone. A shared library cannot tell
 * who asks; these can, for each image has its own. (glibc keeps the same three apart, in
 * libc_nonshared.a.) An image that calls none of them and has no object with a destructor
 * has no end to run.
 *
 * Beside them each program has its entry, `ok_main' (openkal-musl, port/src/image/okm_entry.c). */
#include <pthread.h>
#include <stdlib.h>

int  __cxa_atexit(void (*run)(void*), void* arg, void* image);
int  __cxa_at_quick_exit(void (*run)(void*), void* image);
int  __register_atfork(void (*prepare)(void), void (*parent)(void), void (*child)(void), void* image);
void __cxa_finalize(void* image);

/* What an image is known by to whoever registers something for it: a C++ compiler refers to
 * it for an object with a destructor, and what refers to it brings the end below. */
__attribute__((__visibility__("hidden"))) void* __dso_handle = &__dso_handle;

/* The last of the image's finalisers but the C library's own, 00000: they are run from the
 * last of `.fini_array' to the first, and the linker puts the numbered ones first. */
static void image_ends(void) { __cxa_finalize(&__dso_handle); }
__attribute__((__section__(".fini_array.00001"), __used__)) static void (*at_the_end)(void) = image_ends;

/* What runs is given no argument and takes none. */
#define TAKES_ONE(run) ((void (*)(void*))(void*)(run))

int atexit(void (*run)(void))        { return __cxa_atexit(TAKES_ONE(run), 0, &__dso_handle); }
int at_quick_exit(void (*run)(void)) { return __cxa_at_quick_exit(TAKES_ONE(run), &__dso_handle); }

int pthread_atfork(void (*prepare)(void), void (*parent)(void), void (*child)(void))
{
	return __register_atfork(prepare, parent, child, &__dso_handle);
}
