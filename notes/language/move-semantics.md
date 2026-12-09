# [summ] Move semantics

See cppreference for details. Code: [`code/move-semantics.cpp`](../../code/move-semantics.cpp), [`code/swap.cpp`](../../code/swap.cpp).

- Move semantics came in C++11.
- `a = std::move(b)` picks the `T&&` overload first, else `const T&` or by-value `T`, but never `T&`.
- **Value semantics propagate upwards.** For `class Self { unique_ptr<T> ptr; };` the compiler tries to generate the copy ctor and copy assignment, cannot (they are deleted on `unique_ptr`), so they are implicitly deleted for `Self` too. `Self` is move-only.

## The rules

- **Rule of 0**: define none of copy/move/destructor; let RAII members handle everything.
- **Rule of 3**: if you define any of {copy ctor, copy assignment, destructor}, define all three.
- **Rule of 5**: the same plus move ctor and move assignment.
- **Rule of 4 (and a half)**: write `swap` first, then copy ctor, move ctor, destructor, and one by-value assignment operator using copy/move-and-swap. Exception safety comes for free.

```cpp
friend void swap(T& a, T& b) noexcept {
    using std::swap;   // fall back to std::swap, but allow ADL to find member types' swaps
    swap(a.x, b.x);
    swap(a.buf, b.buf);
}
T& operator=(T other) noexcept { swap(*this, other); return *this; }  // covers copy and move
```

Checklist:

1. Mark moves and `swap` `noexcept` wherever possible. `vector` only moves elements on reallocation if the move ctor is `noexcept`.
2. Guard hand-written assignment with `this != &other` (not needed with copy-and-swap).
3. When optimizing, prefer rule of 0: trivially copyable types are copied with `memcpy`.

## When copy-and-swap is the wrong choice

- Allocator-aware copies, or when you could reuse the existing allocation (copy into the buffer you already have instead of allocating a new one).
- Members with complex setup or state, such as sockets.
- Classes simple enough to be trivially copyable.

See also [value categories](value-categories.md), [copy elision and RVO](copy-elision-and-rvo.md).
