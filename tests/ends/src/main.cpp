// A PROGRAM THAT CARRIES THE LIBRARY ENDS, WITH A THREAD ALIVE (1.0.1; openkal-musl 0.32.1). It runs on okrun 0.8.0 and
// later. A runner of before 0.10.0 does not ask the library for the end, and the library locked its streams twice there:
// with a second thread, which is when it takes locks, the program stood still. Under a later one a program that began
// from a snapshot was not told of its end: the thread-local objects of its first thread were not destroyed, and what was
// registered ran after the finalisers.
//
// Nothing here is flushed. What is seen at all, was handed on by the end; and it is written by the static object that
// was constructed first and is destroyed last.
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <semaphore>
#include <string>
#include <thread>

static std::string& ran() { static std::string* const s = new std::string; return *s; }

static void check(bool held, const char* what, int& failures) {
    std::cout << (held ? "  ok   " : "  FAIL ") << what << '\n';
    failures += !held;
}

struct last {
    ~last() {
        int failures = 0;
        // A file more is opened and closed: the list of them is under a lock of the library.
        { std::ofstream f("ends.tmp"); f << ran(); }
        std::string kept;
        { std::ifstream f("ends.tmp"); f >> kept; }
        std::remove("ends.tmp");
        check(ran() == "main,joined,thread-local,registered,static", ("each ran, in its order: " + ran()).c_str(), failures);
        check(kept == ran(), "the streams serve what runs at the end", failures);
        std::cout << "-- failures: " << failures << " --\n";
    }
} g_last;

struct says {
    const char* what;
    ~says() { ran() += what; }
};
static says g_static{ ",static" };
static thread_local says t_main{ ",thread-local" };

static std::binary_semaphore g_never{0};

int main() {
    ran() += "main";
    std::thread([] { g_never.acquire(); }).detach();
    std::thread([] { static thread_local says t{ ",joined" }; (void)&t; }).join();
    (void)&t_main;
    std::atexit([] { ran() += ",registered"; });
}
