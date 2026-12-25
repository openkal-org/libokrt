// Two major versions of the library in one process (docs/abi.md; design 2026-12-25, V33 and M60): a program of one
// opens a library of the other. Between them there is C.
#include <dlfcn.h>
#include <link.h>

#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>

static int g_failures;

static void check(bool held, const char* what) {
    std::printf("  %s %s\n", held ? "ok  " : "FAIL", what);
    std::fflush(stdout);
    if (!held) ++g_failures;
}

static int libraries() {
    int n = 0;
    dl_iterate_phdr([](dl_phdr_info* i, size_t, void* p) { *static_cast<int*>(p) += std::string_view(i->dlpi_name).contains("libokrt-"); return 0; }, &n);
    return n;
}

int main() {
    check(libraries() == 1, "a program of this version has one library");
    void* const second = dlopen("libsecond.okso", RTLD_NOW);
    check(second != nullptr, "it opens a library of another major version");
    if (!second) { std::printf("       %s\n", dlerror()); return 1; }
    check(libraries() == 2, "which brings its own");
    const auto words = reinterpret_cast<int (*)(const char*)>(dlsym(second, "second_words"));
    const auto other = reinterpret_cast<void* (*)()>(dlsym(second, "second_malloc"));
    check(words("a b a c") == 3 && words("") == -1, "objects and exceptions of the one stay within it");
    check(other() != reinterpret_cast<void*>(&std::malloc), "each allocates for itself");
    try { throw std::string("mine"); } catch (const std::string& s) { check(s == "mine", "and so do those of the other"); }
    dlclose(second);
    check(libraries() == 1, "closed, it takes its library with it");
    std::printf("-- failures: %d --\n", g_failures);
    return g_failures != 0;
}
