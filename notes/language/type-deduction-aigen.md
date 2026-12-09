## Simplified Notes (Scott Meyers' Effective Modern C++: Items 1 & 2)
## Template Type Deduction (Item 1)

* References are ignored: If you pass an argument that is a reference, the compiler drops the reference part first, then figures out the type.
* The Lvalue Exception: If a function takes a universal reference (T&&) and you pass it an lvalue, both T and the parameter become lvalue references (&).
* Const/Volatile are dropped: If a function takes an argument by value (copies it), const and volatile modifiers are stripped away. The copy is a fresh, modifiable variable.
* Arrays and Functions turn into pointers: Array names and function names automatically turn into pointers unless you bind them directly to a reference parameter.

## Auto Type Deduction (Item 2)

* The {} Braced List Difference: auto type deduction works exactly like template deduction with one exception: auto x = {1, 2}; automatically creates a std::initializer_list. A template function called with {1, 2} will fail to deduce the type unless you explicitly write out std::initializer_list.
* Context Matters: If you use the keyword auto for a function return type or a lambda parameter, it actually uses template rules, meaning it will not understand braced initializer lists {}.
* auto on a T[N] type decays to T*
* auto& on a T[N] preserves length info as (T&)[3] - reference to array (array full of references isn't allowed, unless u use std::reference_wrapper)

## Examples
* Eg: auto&& return type just applies the regular T&& forwarding refernece rules to determine return type
* Eg: decltype(auto) return type means return type is literally whatever comes after the `return ` statement, wrapped in decltype - `return x` -> int ; `return (x)` -> int&!

```cpp
const int x = 10; auto a = x;       // Type: int          (copies value, drops const)
int x = 10;       const auto a = x; // Type: const int    (copies value, forces const)
const int x = 10; auto& a = x;      // Type: const int&   (binds reference, preserves const)
int x = 10;       const auto& a = x;// Type: const int&   (binds read-only reference to any variable)
const int x = 10; auto* a = &x;     // Type: const int*   (matches pointer structure, preserves const)
const int x = 10; auto&& a = x;     // Type: const int&   (absorbs lvalue context completely)
```
