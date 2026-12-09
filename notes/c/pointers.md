# C-pointers
Reference: https://en.cppreference.com/w/cpp/language/pointer
```c
int x = 10, * p = &x;  // p points to x
int** pp = &p;  // pp points to p
```

## Syntax
```c
T* [attr] [cv] declarator
```
`cv = const|volatile` qualifies the pointer itself not the object being pointed to
qualification of the type of object being pointed to is done before `T`

### Pointers to objects
as usual. even works for object members.
```cpp
int* px = &c.x;   // value of px is "pointer to c.x"
int* pxe= px + 1; // value of pxe is "pointer past the end of c.x"
```
### Array pointers
```cpp
int a[2];
int (*ap)[2] = &a;     // pointer to array of 2 ints

// implicity array-to-pointer conversion
int a[2];
int* p1 = a; // pointer to the first element a[0] (an int) of the array a
 
int b[6][3][8];
int (*p2)[3][8] = b; // pointer to the first element b[0] of the array b,
                     // which is an array of 3 arrays of 8 ints
```
### Void pointers
```cpp
int n = 1;
int* p1 = &n;
void* pv = p1;
int* p2 = static_cast<int*>(pv);  // requires static_cast or explicit cast
```
### Function pointers
```cpp
void f(int);
void (*p1)(int) = &f;
void (*p2)(int) = f; // same as &f due to function-to-ptr implicit cast

void (*a[10])(int); // arr of ptrs to fns (cant do arr of fns or refs)

// using named type alias
using F = void(int);
F* a[10]; // OK: array of pointers to functions

// dereferencing
int f();
int (*p)() = f;  // pointer p is pointing to f
int (&r)() = *p; // the lvalue that identifies f is bound to a reference
r();             // function f invoked through lvalue reference
(*p)();          // function f invoked through the function lvalue
p();             // function f invoked directly through the pointer
```
### Constness
- If cv appears before `*` in the pointer declaration, it is part of the declaration specifier sequence and applies to the pointed-to object.
- If cv appears after `*` in the pointer declaration, it is part of the [declarator](https://en.cppreference.com/w/cpp/language/declarations#Declarators "cpp/language/declarations") and applies to the pointer that's being declared.
```cpp
// pc is a non-const pointer to const int
// cpc is a const pointer to const int
// ppc is a non-const pointer to non-const pointer to const int
const int ci = 10, *pc = &ci, *const cpc = pc, **ppc = &pc;
```
### Null pointers
### Invalid pointers
