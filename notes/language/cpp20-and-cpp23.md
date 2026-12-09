# what version i use

C++23. It has C++20 plus some improvements.

### C++23 changes

- monadic error handling in std::expected
- constexpr additions!
    - if consteval - support (branch based on execution context)
    - you can now use runtime constructs as long as they are not run!
    - static and thread_local variables in functions
    - std::vector, string, unique_ptr are allowed now - 20 added vector btw
        - still cant leak them tho
    - DID NOT HAVE: full exception support - added in 26
    - !!! if an exception is trigger at compile time, hard error in c++23, just not descriptive
- deducing this! **Barry Revzin worked on this!**
    - makes generic programming easy
    - see blog: https://devblogs.microsoft.com/cppblog/cpp23-deducing-this/
    - makes CRTP templateless! move templatedness to the actual method calls
    - lambdas also take `this auto&& self` to refer to self, recursive lambdas!
- modules! import std; idk how it works
- flat adaptors - flat_map / flat_set
    - focus on cache locality and data oriented design
- std::print[ln] to support std::format
- multidimensional views: mdspan
    - eg: reinterpret raw n-sized vector as n1xn2..nk sized tensor (prod_i ni = n)

### C++20 features touched upon

- ranges: added adaptors - views::zip, views::enumerate, ranges::contains
- c++20 added many constexpr features - c++23 further improve constexpr density in stl liek cmath
- functional/declarative and more data-oriented design is being pushed forward; c++23 only built on that

---

### C++ 20’s Big Four

1. Ranges
    1. Build lazy evaluation pipelines
    2. projections, caching begin for lazy eval, chaining ops
    3. simplify syntax
2. Concepts
    1. explicitly state requirements
3. Coroutines - idk
4. Modules

Plus:

- Spaceship operator
    - strong_ordering / weak_ordering / partial_ordering / unordered
    - they do NOT return 0/1 instead
    - strong_ordering::{less,equal,greater}
    - weak_ordering::{less,equivalent,greater} ..(for eg: Apple === apple here)
    - partial_ordering::{less,equivalent,greater,unordered}
        - insufficient for map/set/binarysearch
    - sometimes you need to write operator== as well
    - mostly for aggregate types you can `=default` these operators
- std::span - non-owning wrapper over T*
    - literally wraps (const T*, size) [or just const T* if size is given at compile time]
    - lightweight modern safe replacement for (const cahr* ptr, size_t size) - 16/8 bytes
    - it does not do bound checking with [] or subspan
- std::jthread - gracefully accepts stop_token to check if it should kill itself
