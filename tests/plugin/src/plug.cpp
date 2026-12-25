#include "plug.h"

#include <cstdlib>
#include <pthread.h>
#include <thread>

#ifndef PLUG_VERSION
#define PLUG_VERSION 1
#endif

namespace {

plug_log* g_log;
void say(const char* what) { if (g_log) g_log(what); }

struct object { const char* what; ~object() { say(what); } };
object g_object{"object "};

class triangle : public store::shape {
public:
    double area() const override { return 0.5; }
    std::string name() const override { return "a triangle, of the plugin's own code"; }
};

}  // namespace

int   plug_version(void) { return PLUG_VERSION; }
void* plug_malloc(void) { return reinterpret_cast<void*>(&malloc); }
void  plug_begin(plug_log* log) { g_log = log; }

void plug_registers(void) {
    std::atexit([] { say("atexit "); });
    std::at_quick_exit([] { say("quick "); });
    const auto handler = [] { say("fork "); };
    pthread_atfork(handler, handler, handler);
}

void plug_shape(std::unique_ptr<store::shape>* out) { *out = std::make_unique<triangle>(); }
void plug_throws(int code) { throw plug_error(code); }

void plug_keeps(std::exception_ptr* out, int code) {
    try { plug_throws(code); } catch (...) { *out = std::current_exception(); }
}

void plug_starts(std::atomic<int>* go, std::atomic<int>* done) {
    std::thread([=] {
        go->wait(0);
        done->store(PLUG_VERSION);
        done->notify_all();
    }).detach();
}

void plug_of_this_thread(void) {
    thread_local object own{"thread "};
    (void)own;
}

int common_name(void) { return 3; }
