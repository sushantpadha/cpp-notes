# Pointers

Reference: [cppreference: pointer declaration](https://en.cppreference.com/w/cpp/language/pointer). The examples use C++ casts where C would use a plain cast.

```cpp
int x = 10, *p = &x;  // p points to x
int** pp = &p;        // pp points to p
```

## Syntax

```cpp
T* [attr] [cv] declarator
```

The `cv` (`const`/`volatile`) after `*` qualifies the pointer itself. Qualifiers for the pointed-to object go before or next to `T`.

## Pointers to objects

Work for any object, including members.

```cpp
struct C { int x; } c;
int* px  = &c.x;   // pointer to c.x
int* pxe = px + 1; // one past the end of c.x: valid to form and compare, not to dereference
```

## Pointers to arrays

```cpp
int a[2];
int (*ap)[2] = &a;   // pointer to an array of 2 ints

// array-to-pointer conversion
int* p1 = a;         // pointer to a[0]

int b[6][3][8];
int (*p2)[3][8] = b; // pointer to b[0], which is an array of 3 arrays of 8 ints
```

## Void pointers

```cpp
int n = 1;
int* p1 = &n;
void* pv = p1;                    // any object pointer converts to void* implicitly
int* p2 = static_cast<int*>(pv);  // C++ needs a cast back; C converts implicitly
```

## Function pointers

```cpp
void f(int);
void (*p1)(int) = &f;
void (*p2)(int) = f;   // same: function-to-pointer conversion

void (*a[10])(int);    // array of pointers to functions (no arrays of functions or of references)

using F = void(int);   // alias for the function type
F* b[10];              // same as a

int g();
int (*p)() = g;
int (&r)() = *p;       // *p is an lvalue naming g; bind a reference to it
r();                   // call through the reference
(*p)();                // call through the function lvalue
p();                   // call through the pointer
```

## Constness

- `cv` **before** `*` is part of the declaration specifiers and applies to the pointed-to object.
- `cv` **after** `*` is part of the declarator and applies to the pointer being declared.

```cpp
// pc:  non-const pointer to const int
// cpc: const pointer to const int
// ppc: non-const pointer to non-const pointer to const int
const int ci = 10, *pc = &ci, *const cpc = pc, **ppc = &pc;
```

The reading rules are in [declaration syntax](declaration-syntax.md).

## Null pointers

- C++: use `nullptr` (type `std::nullptr_t`). It converts to any pointer type but not to integers, so `f(nullptr)` picks the pointer overload where `f(NULL)` or `f(0)` may pick `f(int)`.
- C: `NULL` is `0` or `(void*)0`; C23 adds `nullptr` too.
- Dereferencing a null pointer is undefined behaviour.

## Invalid pointers

A pointer becomes invalid (dangling) when the object it points to ends its lifetime: a freed heap block, a local after its function returns, an element after a `vector` reallocates. Dereferencing it, and in C++ even reading its value in some cases, is undefined behaviour. Only one-past-the-end pointers are valid without pointing at an object, and they can only be compared or used in arithmetic.
