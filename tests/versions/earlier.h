// A library built with the earlier of two releases, for a program built with the later one.
#pragma once
#include <string>

extern "C" int scale(int x);                // libokrt's, as each release means it
std::string earlier_scaled(int x);          // `scale' of the release it was built with; std::out_of_range below zero
