// One run-time for all the images of a process (libokrt-1.okso), and what follows from it. It ends with the
// line `-- failures: 0 --' where all of it holds.
#include <cstdio>
#include <cstring>

#include "check.h"

static int g_failures;

void check(bool held, const char* what) {
    std::printf("  %s %s\n", held ? "ok  " : "FAIL", what);
    std::fflush(stdout);
    if (!held) ++g_failures;
}

int main(int argc, char** argv) {
    const auto wanted = [&](const char* name) { return argc < 2 || std::strcmp(argv[1], name) == 0; };
    if (wanted("shared")) objects_and_exceptions();
    if (wanted("plugins")) plugins();
    if (wanted("replaced")) replaced_in_use();
    std::printf("-- failures: %d --\n", g_failures);
    return g_failures != 0;
}
