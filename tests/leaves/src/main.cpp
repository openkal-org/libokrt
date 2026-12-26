// A PROGRAM ENDS BESIDE THREADS THAT HAVE NOT BEGUN. With openkal-musl 0.32.0 one that began from a snapshot gave their
// stacks back first, and one start in eight ended by SIGSEGV on a busy machine: a build, whose steps are such programs,
// failed at a step that differed each time. It is a matter of time, so tests/run.sh asks for it often, many at once.
#include <cstdio>
#include <thread>

int main() {
    for (int i = 0; i < 2; ++i) std::thread([] {}).detach();
    std::puts("-- failures: 0 --");
}
