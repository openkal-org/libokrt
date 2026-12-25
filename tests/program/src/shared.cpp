// A program and two libraries over one run-time: objects go from one to another and are released wherever they
// end, an exception is caught by its type, and a type is one type (libokrt docs/abi.md; design 2026-12-25, V9).
#include "other.h"

#include <iostream>
#include <sstream>
#include <thread>
#include <typeinfo>

#include "check.h"

namespace {

std::string caught(store::failure what) {
    try { store::fail(what); }
    catch (const store::not_found& e) { return std::string("not_found: ") + e.what(); }
    catch (const std::out_of_range& e) { return std::string("out_of_range: ") + e.what(); }
    catch (int n) { return "number: " + std::to_string(n); }
    return "nothing";
}

}  // namespace

void objects_and_exceptions() {
    auto all = store::shapes(3);
    all.push_back(other::round(2));
    check(all.size() == 4 && all[2]->area() == 9 && all[3]->name() == "a circle", "objects of two libraries are called through one interface");
    check(store::total(std::move(all)) == 26, "and released by one of them");
    check(store::joined({"words", "made", "here,", "each of a length that needs memory of its own"}).size() == 62, "a container made here is released there");
    check(store::counted("a b a c a")["a"] == 3, "and one made there, here");

    check(caught(store::failure::own) == "not_found: no shape of that name", "an exception of the library's own type is caught by it");
    check(caught(store::failure::standard) == "out_of_range: beyond the end", "one of the standard's by its");
    check(caught(store::failure::number) == "number: 42", "and a number as a number");
    check(other::caught_there(store::failure::own) == "not_found: no shape of that name", "one library catches the other's");

    const auto round = other::round(5);
    const store::square plain(1);
    check(dynamic_cast<const other::circle*>(round.get()) && !dynamic_cast<const other::circle*>(static_cast<const store::shape*>(&plain)), "dynamic_cast knows what an object is, here");
    check(other::radius_of(*round) == 5 && other::radius_of(plain) == 0, "and there");
    check(typeid(*round) == typeid(other::circle) && typeid(plain) == typeid(store::square), "a type is one type");

    std::string again;
    const auto kept = store::kept(store::failure::own);
    std::thread([&] {
        try { std::rethrow_exception(kept); }
        catch (const store::not_found& e) { again = e.what(); }
    }).join();
    check(again == "no shape of that name", "an exception kept there is thrown again on another thread");

    store::of_this_thread() = 9;
    int other_thread = 0;
    std::thread([&] { other_thread = store::of_this_thread(); }).join();
    check(store::of_this_thread() == 9 && other_thread == 7, "a thread-local variable of a library is each thread's own");

    check(store::adder(5)(37) == 42, "a function object made there is called here");
    std::ostringstream text;
    store::say(text, "hello");
    check(text.str() == "store says hello", "a library writes to a stream of the program's");
    std::cout.setf(std::ios::hex, std::ios::basefield);
    store::say(std::cout, "");
    std::cout << 255 << std::dec << "\n";
    check(store_common_name() == 1 && other_common_name() == 2, "a name two libraries have is each one's own");
}
