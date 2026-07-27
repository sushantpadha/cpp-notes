#include <type_traits>
#include <cstddef>
#include <iostream>

#include <meta> // for reflections stuff

// g++ -freflection -std=c++26 concept.cpp -o concept && ./concept

template <typename T>
concept Numeric = std::is_integral_v<T> || std::is_floating_point_v<T>;

template <typename T>
concept Printable = requires(T a) {
    { std::declval<std::ostream>() << a } -> std::same_as<std::ostream &>;
};

template <typename T>
requires Numeric<T> && Printable<T>
T add(T a, T b) {
    std::cout << "[numeric+printable] type: " << std::meta::display_string_of(^^T) << "\n";
    return a + b;
}

// --- specificity
template <typename T>
concept Float = Numeric<T> && Printable<T> && std::is_floating_point_v<T>;

template <typename T>
requires Float<T>
T add(T a, T b) {
    std::cout << "[float] type: " << std::meta::display_string_of(^^T) << "\n";
    return a + b;
}

int main() {
    add(1, 2);
    // add(1, 2.); // template deduction fails
    add(1., 1.);
    auto a = reinterpret_cast<std::size_t>(const_cast<char*>("123"));
    add(a, a);
    return 0;
}