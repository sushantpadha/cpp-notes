# [summ] Type deduction

Simplified notes on Scott Meyers, *Effective Modern C++*, Items 1 and 2. Code: [`code/type-deduction-it1-2/`](../../code/type-deduction-it1-2).

## Template type deduction (Item 1)

For `template <typename T> void f(ParamType p);` called as `f(expr)`:

- **References are ignored first.** If `expr` is a reference, the reference part is dropped before matching.
- **Forwarding references (`T&&`) are the exception.** Pass an lvalue and both `T` and the parameter become lvalue references.
- **By value drops cv.** If the parameter is a plain `T`, top-level `const` and `volatile` are stripped: the copy is a new, modifiable object.
- **Arrays and functions decay to pointers**, unless the parameter is a reference. Then `T` deduces as the array type, length included.

## auto type deduction (Item 2)

`auto` follows template deduction, with one exception:

- **Braced lists.** `auto x = {1, 2};` deduces `std::initializer_list<int>`. A template called with `{1, 2}` fails to deduce unless the parameter is written as `std::initializer_list<T>`.
- `auto` as a function return type or lambda parameter uses *template* rules, so it does not accept braced lists.
- `auto` on a `T[N]` decays to `T*`.
- `auto&` on a `T[N]` keeps the length: the type is `T (&)[N]`, a reference to an array. (An array of references is not allowed; use `std::reference_wrapper`.)

```cpp
const int cx = 10;
int x = 10;

auto a1 = cx;         // int         copies, drops const
const auto a2 = x;    // const int   copies, adds const
auto& a3 = cx;        // const int&  binds a reference, keeps const
const auto& a4 = x;   // const int&  read-only reference to anything
auto* a5 = &cx;       // const int*  matches the pointer, keeps const
auto&& a6 = cx;       // const int&  forwarding reference to an lvalue
auto&& a7 = 10;       // int&&       forwarding reference to an rvalue
```

## Return types

- `auto` return: template rules, so the result decays to a value.
- `auto&&` return: forwarding-reference rules.
- `decltype(auto)` return: exactly `decltype(return-expression)`.

### The decltype(auto) trap

`decltype(x)` and `decltype((x))` differ:

```cpp
decltype(x)    // the declared type of x: T
decltype((x))  // (x) is an lvalue expression: T&
```

An unparenthesized id-expression gives the declared type; every other expression gives a type that reflects its value category (lvalue → `T&`, xvalue → `T&&`, prvalue → `T`). That one rule explains the trap:

```cpp
decltype(auto) f() { int x = 0; return x; }    // int f(): fine
decltype(auto) g() { int y = 0; return (y); }  // int& g(): dangling reference to a local, UB
```

See also [value categories](value-categories.md).
