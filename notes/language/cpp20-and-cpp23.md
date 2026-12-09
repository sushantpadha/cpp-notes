# What version I use: C++23

C++23 is C++20 plus a set of improvements.

## C++23 changes

- **`std::expected`** with monadic error handling (`and_then`, `transform`, `or_else`).
- **More `constexpr`**
  - `if consteval`: branch on whether evaluation is at compile time.
  - Non-literal variables, `goto` and labels may appear in a `constexpr` function as long as they are not evaluated at compile time.
  - `static` and `thread_local` variables in `constexpr` functions (P2647: `static constexpr` ones).
  - `constexpr` `unique_ptr`. (`vector` and `string` became `constexpr` in C++20.) Allocations still cannot leak out of constant evaluation.
  - Not yet: exceptions during constant evaluation; a `throw` reached at compile time is a hard, non-descriptive error. C++26 adds `constexpr` exceptions.
- **Deducing `this`** (explicit object parameter, Barry Revzin et al.)
  - [MSVC blog post](https://devblogs.microsoft.com/cppblog/cpp23-deducing-this/)
  - Makes CRTP template-free: the templatedness moves onto the member function call.
  - Lambdas can take `this auto&& self`, so recursive lambdas work.
- **Modules for the standard library**: `import std;`
- **Flat adaptors**: `flat_map`, `flat_set` (sorted contiguous storage, cache-friendly). See [`code/stl-containers/`](../../code/stl-containers).
- `std::print` / `std::println` built on `std::format`.
- **`mdspan`**: a multidimensional view, e.g. viewing a flat buffer of `n` elements as an `n1 x n2 x ... x nk` tensor with `n1*...*nk = n`.

## C++20 features touched on

- Ranges adaptors; C++23 adds `views::zip`, `views::enumerate`, `ranges::contains`.
- C++20 added many `constexpr` features; C++23 makes more of the library `constexpr` (e.g. parts of `<cmath>`).
- The direction is functional/declarative and data-oriented; C++23 builds on C++20.

## C++20's big four

1. **Ranges**: lazy pipelines, projections, chaining, simpler call syntax.
2. **Concepts**: state template requirements explicitly.
3. **Coroutines**: (not studied yet)
4. **Modules**

Also:

- **Spaceship operator `<=>`**
  - Returns an ordering type, not an int: `strong_ordering::{less, equal, greater}`, `weak_ordering::{less, equivalent, greater}` (e.g. case-insensitive strings, "Apple" equivalent to "apple"), `partial_ordering::{less, equivalent, greater, unordered}` (e.g. floats with NaN).
  - `partial_ordering` is not enough for `map`, `set` or binary search.
  - A user-written `<=>` does not give you `==`; write `operator==` too. For aggregates, `= default` both.
- **`std::span`**: non-owning view over contiguous `T`.
  - Stores `(T*, size)` (16 bytes), or just `T*` (8 bytes) with a compile-time extent.
  - A safer replacement for `(const char* ptr, size_t size)` pairs.
  - No bounds checking on `[]` or `subspan` (C++26 adds `.at()`).
- **`std::jthread`**: joins on destruction and takes a `std::stop_token` so the thread can check whether it should stop.
