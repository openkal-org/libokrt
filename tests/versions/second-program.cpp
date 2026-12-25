// A program of the other major version, run from the directory that holds both.
#include <cstdio>

#include "second.h"

int main() {
    const bool held = second_words("one two one") == 2 && second_words("") == -1;
    std::printf("  %s a program of another major version\n-- failures: %d --\n", held ? "ok  " : "FAIL", !held);
    return !held;
}
