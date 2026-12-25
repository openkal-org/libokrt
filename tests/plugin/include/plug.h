// What the plugin offers, by name. Objects and exceptions are the C++ ones: one run-time, one `store'.
#pragma once
#include <atomic>
#include <exception>
#include <memory>

#include "store.h"

// Known to both by its declaration alone: a type is found by its name.
struct plug_error : std::exception {
    int code;
    explicit plug_error(int c) : code(c) {}
    const char* what() const noexcept override { return "an error of the plugin's own"; }
};

using plug_log = void(const char*);

extern "C" {
STORE_API int   plug_version(void);
STORE_API void* plug_malloc(void);                       // the address it calls
STORE_API void  plug_begin(plug_log*);                   // from here on its objects say when they end
STORE_API void  plug_registers(void);                    // functions for every kind of end
STORE_API void  plug_shape(std::unique_ptr<store::shape>*);
STORE_API void  plug_throws(int code);
STORE_API void  plug_keeps(std::exception_ptr*, int code);
STORE_API void  plug_starts(std::atomic<int>* go, std::atomic<int>* done);   // a thread that outlives the call
STORE_API void  plug_of_this_thread(void);               // an object of the calling thread's, with a destructor
STORE_API int   common_name(void);
}
