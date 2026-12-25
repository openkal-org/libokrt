#pragma once
extern "C" {
// How many different words a text has, or -1 where it has none: C++ within, C between.
__attribute__((__visibility__("default"))) int second_words(const char* text);
__attribute__((__visibility__("default"))) void* second_malloc(void);
}
