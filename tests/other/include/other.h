#pragma once
#include "store.h"

namespace other {
class STORE_API circle : public store::shape {
public:
    explicit circle(double radius) : radius_(radius) {}
    double area() const override;
    std::string name() const override;
    double radius() const { return radius_; }
private:
    double radius_;
};
STORE_API std::unique_ptr<store::shape> round(double radius);
STORE_API std::string caught_there(store::failure);      // thrown in `store', caught in `other'
STORE_API double radius_of(const store::shape&);         // by dynamic_cast; 0 of what is no circle
}  // namespace other

extern "C" STORE_API int other_common_name(void);
