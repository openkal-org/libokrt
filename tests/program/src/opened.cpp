// What a program opens while it runs: it finds the run-time and the libraries that are there, and it goes when
// nothing of it is in use (openkal-image docs/images.md; design 2026-12-25, V10 and V32).
#include <dlfcn.h>
#include <link.h>
#include <sys/resource.h>
#include <unistd.h>

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <thread>

#include "check.h"
#include "plug.h"

namespace {

constexpr const char* kPlugin = "libplug.okso";

std::string g_said;
void said(const char* what) { g_said += what; }

struct Opened {
    void* image;
    explicit Opened(const char* name = kPlugin, int mode = RTLD_NOW) : image(dlopen(name, mode)) {}
    template <class F> F* get(const char* name) const { return reinterpret_cast<F*>(dlsym(image, name)); }
};

// Opening is also the moment an image goes that was let go by a function of its own.
bool is_there(const char* name = kPlugin) {
    void* const held = dlopen(name, RTLD_NOW | RTLD_NOLOAD);
    if (held) dlclose(held);
    return held != nullptr;
}

bool goes_within(std::chrono::seconds limit) {
    for (const auto end = std::chrono::steady_clock::now() + limit; std::chrono::steady_clock::now() < end;) {
        if (!is_there()) return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    return false;
}

int images() {
    int n = 0;
    dl_iterate_phdr([](dl_phdr_info*, size_t, void* p) { ++*static_cast<int*>(p); return 0; }, &n);
    return n;
}

long peak_kib() {
    rusage used{};
    getrusage(RUSAGE_SELF, &used);
    return used.ru_maxrss;
}

double nanoseconds_of_a_block() {
    const auto begin = std::chrono::steady_clock::now();
    for (int i = 0; i < 20000; ++i) {
        void* volatile p = std::malloc(64);
        std::free(p);
    }
    return std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - begin).count() / 20000;
}

}  // namespace

void plugins() {
    const int before = images();
    const double block = nanoseconds_of_a_block();
    {
        const Opened p;
        check(p.image != nullptr, "a plugin is opened");
        if (!p.image) { std::printf("       %s\n", dlerror()); return; }
        check(images() == before + 1, "it brings one image: the run-time and `store' are the process's");
        check(p.get<void*()>("plug_malloc")() == reinterpret_cast<void*>(&malloc), "its allocator is the program's");
        std::unique_ptr<store::shape> shape;
        p.get<void(std::unique_ptr<store::shape>*)>("plug_shape")(&shape);
        check(shape && shape->area() == 0.5 && shape->name() == "a triangle, of the plugin's own code", "an object of its own code is used here");
        shape.reset();
        int code = 0;
        try { p.get<void(int)>("plug_throws")(3); } catch (const plug_error& e) { code = e.code; }
        check(code == 3, "an exception of its own type is caught by that type");
        check(p.get<int()>("common_name")() == 3 && store_common_name() == 1, "a name both have is each one's own");

        void* const direct = dlopen("libstore.okso", RTLD_NOW);
        check(direct && dlsym(direct, "store_common_name") == reinterpret_cast<void*>(&store_common_name) && images() == before + 1,
              "a library that is needed and opened is one image");
        if (direct) dlclose(direct);

        p.get<void(plug_log*)>("plug_begin")(said);
        p.get<void()>("plug_registers")();
        dlclose(p.image);
        check(!is_there() && images() == before, "it goes when it is closed");
        check(g_said == "atexit object ", "what it registered for the end, and its objects, ended with it");
        g_said.clear();
        if (const auto child = fork(); child == 0) _exit(0);
        check(g_said.empty(), "and nothing of it is called where the program is duplicated");
    }
    check(store_common_name() == 1 && nanoseconds_of_a_block() < 20 * block + 2000, "what it shared is as it was");
    {
        const Opened p;
        std::atomic<int> go = 0, done = 0;
        p.get<void(std::atomic<int>*, std::atomic<int>*)>("plug_starts")(&go, &done);
        dlclose(p.image);
        check(is_there(), "a plugin stays while a thread it started runs");
        go = 1;
        go.notify_all();
        done.wait(0);
        check(done == 1 && goes_within(std::chrono::seconds(20)), "and goes when that has ended");
    }
    {
        const Opened p;
        std::exception_ptr kept;
        p.get<void(std::exception_ptr*, int)>("plug_keeps")(&kept, 4);
        dlclose(p.image);
        int code = 0;
        try { std::rethrow_exception(kept); } catch (const plug_error& e) { code = e.code; }
        check(code == 4 && is_there(), "it stays while an exception of it is kept");
        kept = nullptr;
        check(goes_within(std::chrono::seconds(20)), "and goes with that");
    }
    {
        g_said.clear();
        const Opened p;
        p.get<void(plug_log*)>("plug_begin")(said);
        std::atomic<int> used = 0, end = 0;
        std::thread user([&] {
            p.get<void()>("plug_of_this_thread")();
            used = 1;
            used.notify_all();
            end.wait(0);
        });
        used.wait(0);
        dlclose(p.image);
        check(is_there() && g_said.empty(), "it stays while a thread has an object of it");
        end = 1;
        end.notify_all();
        user.join();
        check(goes_within(std::chrono::seconds(20)) && g_said == "thread object ", "and goes when the thread's objects have ended");
    }
}

// A plugin's file is replaced while the program runs, by the version that is not in use, a thousand times. Each
// opening is of the file that is there; the one before it is still open.
void replaced_in_use() {
    namespace fs = std::filesystem;
    std::string bytes[2];
    for (int i = 0; i < 2; ++i) {
        std::ifstream in(i == 0 ? "libplug.okso" : "libplug-2.okso", std::ios::binary);
        bytes[i].assign(std::istreambuf_iterator<char>(in), {});
    }
    check(!bytes[0].empty() && !bytes[1].empty() && bytes[0] != bytes[1], "two versions of a plugin are here");
    const fs::path at = fs::absolute("in-use.okso"), next = fs::absolute("in-use.next");
    const auto open = [&](int version) {
        std::ofstream(next, std::ios::binary) << bytes[version - 1];
        fs::rename(next, at);
        return Opened(at.c_str());
    };
    const int before = images();
    int right = 0, most = 0;
    long settled = 0;
    Opened last = open(1);
    for (int i = 0; i < 1000; ++i) {
        if (i == 100) settled = peak_kib();
        const int version = i % 2 ? 1 : 2;
        const Opened now = open(version);
        if (now.image && now.get<int()>("plug_version")() == version && last.get<int()>("plug_version")() == 3 - version) ++right;
        most = std::max(most, images());
        dlclose(last.image);
        last = now;
    }
    dlclose(last.image);
    fs::remove(at);
    check(right == 1000, "each opening is of the version that is there, beside the one before");
    check(most == before + 2 && images() == before, "and none is left");
    std::printf("       the peak grew by %ld KiB in nine hundred of them, of %zu KiB each\n", peak_kib() - settled, bytes[0].size() / 1024);
    check(peak_kib() - settled < 16 * 1024, "nor its memory");
}
