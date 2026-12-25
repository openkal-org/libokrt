// What a library hands a program and takes from it, in C++: objects, exceptions, functions.
#pragma once
#include <exception>
#include <functional>
#include <iosfwd>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#define STORE_API __attribute__((__visibility__("default")))

namespace store {

class STORE_API shape {
public:
    virtual ~shape();
    virtual double area() const = 0;
    virtual std::string name() const = 0;
};

class STORE_API square : public shape {
public:
    explicit square(double side) : side_(side) {}
    double area() const override;
    std::string name() const override;
private:
    double side_;
};

class STORE_API not_found : public std::runtime_error {
public:
    explicit not_found(const std::string& what);
    ~not_found() override;
};

enum class failure { standard, own, number };

STORE_API std::vector<std::unique_ptr<shape>> shapes(int count);
STORE_API std::string joined(std::vector<std::string> words);        // the words are released there
STORE_API double total(std::vector<std::unique_ptr<shape>> of);      // and so are these
STORE_API std::map<std::string, int> counted(std::string_view text);
STORE_API void fail(failure);
STORE_API std::exception_ptr kept(failure);
STORE_API std::function<int(int)> adder(int by);
STORE_API int& of_this_thread();
STORE_API void say(std::ostream&, std::string_view);
STORE_API const std::string& early();                                // made before the program begins

}  // namespace store

// A name `other' has as well.
extern "C" STORE_API int common_name(void);
extern "C" STORE_API int store_common_name(void);
