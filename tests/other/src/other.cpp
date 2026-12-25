#include "other.h"

namespace other {

double circle::area() const { return 3.0 * radius_ * radius_; }
std::string circle::name() const { return "a circle"; }

std::unique_ptr<store::shape> round(double radius) { return std::make_unique<circle>(radius); }

std::string caught_there(store::failure what) {
    try { store::fail(what); }
    catch (const store::not_found& e) { return std::string("not_found: ") + e.what(); }
    catch (const std::exception& e) { return std::string("exception: ") + e.what(); }
    catch (int n) { return "number: " + std::to_string(n); }
    return "nothing";
}

double radius_of(const store::shape& s) {
    const auto* const c = dynamic_cast<const circle*>(&s);
    return c ? c->radius() : 0;
}

}  // namespace other

extern "C" STORE_API int common_name(void) { return 2; }
int other_common_name(void) { return common_name(); }
