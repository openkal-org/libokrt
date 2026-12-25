#include "second.h"

#include <cstdlib>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>

static std::set<std::string> words(const char* text) {
    std::set<std::string> all;
    std::istringstream in(text);
    for (std::string w; in >> w;) all.insert(w);
    if (all.empty()) throw std::invalid_argument("a text without a word");
    return all;
}

int second_words(const char* text) {
    try { return static_cast<int>(words(text).size()); }
    catch (const std::invalid_argument&) { return -1; }
}

void* second_malloc(void) { return reinterpret_cast<void*>(&std::malloc); }
