#include "earlier.h"

#include <stdexcept>

std::string earlier_scaled(int x) {
    if (x < 0) throw std::out_of_range("below zero");
    return std::to_string(scale(x));
}
