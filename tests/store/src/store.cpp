#include "store.h"

#include <numeric>
#include <ostream>

namespace store {

shape::~shape() = default;
double square::area() const { return side_ * side_; }
std::string square::name() const { return "a square of a side that is described at a length no string holds in itself"; }

not_found::not_found(const std::string& what) : std::runtime_error(what) {}
not_found::~not_found() = default;

std::vector<std::unique_ptr<shape>> shapes(int count) {
    std::vector<std::unique_ptr<shape>> all;
    for (int i = 1; i <= count; ++i) all.push_back(std::make_unique<square>(i));
    return all;
}

std::string joined(std::vector<std::string> words) {
    std::string all;
    for (const auto& w : words) all += (all.empty() ? "" : " ") + w;
    return all;
}

double total(std::vector<std::unique_ptr<shape>> of) {
    return std::accumulate(of.begin(), of.end(), 0.0, [](double sum, const auto& s) { return sum + s->area(); });
}

std::map<std::string, int> counted(std::string_view text) {
    std::map<std::string, int> n;
    while (!text.empty()) {
        const auto end = std::min(text.find(' '), text.size());
        if (end) ++n[std::string(text.substr(0, end))];
        text.remove_prefix(std::min(end + 1, text.size()));
    }
    return n;
}

void fail(failure what) {
    switch (what) {
    case failure::standard: throw std::out_of_range("beyond the end");
    case failure::own:      throw not_found("no shape of that name");
    case failure::number:   throw 42;
    }
}

std::exception_ptr kept(failure what) {
    try { fail(what); } catch (...) { return std::current_exception(); }
    return nullptr;
}

std::function<int(int)> adder(int by) { return [by](int to) { return to + by; }; }

int& of_this_thread() {
    thread_local int own = 7;
    return own;
}

void say(std::ostream& to, std::string_view what) { to << "store says " << what; }

static const std::string g_early = "a string that is made when the library starts, and needs memory";
const std::string& early() { return g_early; }

}  // namespace store

int common_name(void) { return 1; }
int store_common_name(void) { return common_name(); }
