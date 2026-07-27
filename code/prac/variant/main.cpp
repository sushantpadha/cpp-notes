#include "optional.hpp"
#include <iostream>
#include <string>

int main() {
    auto a = manual_lifetime<std::string>();
    a.construct("hello");
    std::cout << a.get() << " @ " << a.ptr() << std::endl;
    a.destroy();
    return 0;
}