// A program that defines its allocation functions defines them for its process: what the libraries and the
// run-time allocate comes from them, and what they release goes to them (docs/abi.md; design 2026-12-25, V25).
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <new>
#include <string>
#include <thread>

#include "own.h"
#include "store.h"

namespace {

int g_failures;
long g_new;

void check(bool held, const char* what) {
    printf("  %s %s\n", held ? "ok  " : "FAIL", what);
    fflush(stdout);
    if (!held) ++g_failures;
}

// After every function registered for the end: the objects of the library have released what they held.
__attribute__((__destructor__(101))) void at_the_end() {
    if (own_foreign) {
        printf("  FAIL %ld blocks of another allocator came back\n", own_foreign);
        fflush(stdout);
        _Exit(3);
    }
}

}  // namespace

void* operator new(std::size_t size) {
    ++g_new;
    if (void* const p = malloc(size ? size : 1)) return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept { free(p); }
void operator delete(void* p, std::size_t) noexcept { free(p); }

int main() {
    check(own_block(store::early().data()), "what a library allocated before the program began is the program's");

    long before = g_new;
    const auto text = store::joined({"words", "that need memory of their own, each of them, wherever it comes from"});
    check(g_new > before && own_block(text.data()), "a container of the library's asks the program's operator new");
    before = g_new;
    delete new std::string(100, 'x');
    check(g_new == before + 2, "and so does one of the program's");

    char* const copy = strdup("a copy the C library makes");
    char* line = nullptr;
    check(own_block(copy) && asprintf(&line, "%s %d", copy, 7) > 0 && own_block(line), "the C library allocates with the program's malloc what the program frees");
    free(copy);
    free(line);
    void* aligned = nullptr;
    check(posix_memalign(&aligned, 256, 1000) == 0 && own_block(aligned) && reinterpret_cast<std::uintptr_t>(aligned) % 256 == 0 && malloc_usable_size(aligned) == 1000,
          "an aligned block is one of the program's");
    free(aligned);
    std::thread([] { delete new int(1); }).join();
    store::total(store::shapes(100));
    check(own_foreign == 0 && own_given > 100 && own_taken > 100, "every block goes back to where it came from");

    printf("-- failures: %d --\n", g_failures);
    return g_failures != 0;
}
