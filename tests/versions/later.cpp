// Images of two releases of the library in one process (docs/abi.md, "Versions"): one file serves both. Each has the
// meaning of a name that it was built with, and objects and exceptions pass between them as within one release.
#include <link.h>

#include <cstdio>
#include <stdexcept>
#include <string_view>

#include "earlier.h"

static int g_failures;

static void check(bool held, const char* what) {
    std::printf("  %s %s\n", held ? "ok  " : "FAIL", what);
    std::fflush(stdout);
    if (!held) ++g_failures;
}

static int libraries() {
    int n = 0;
    dl_iterate_phdr([](dl_phdr_info* i, size_t, void* p) {
        const std::string_view file = i->dlpi_name;
        *static_cast<int*>(p) += file.substr(file.find_last_of("/\\") + 1) == "libokrt.okso";
        return 0;
    }, &n);
    return n;
}

int main() {
    check(libraries() == 1, "the images of two releases have one library");
    check(scale(2) == 200, "a name means to this program what it means since the later release");
    check(earlier_scaled(2) == "20", "and to a library of the earlier one what it meant then");
    bool caught = false;
    try { earlier_scaled(-1); } catch (const std::out_of_range& e) { caught = std::string_view(e.what()) == "below zero"; }
    check(caught, "an exception of the library is caught here by its type");
    std::printf("-- failures: %d --\n", g_failures);
    return g_failures != 0;
}
