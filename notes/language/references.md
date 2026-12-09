# References

- [cppreference: reference declaration](https://en.cppreference.com/w/cpp/language/reference)
- [SO: pointer vs reference](https://stackoverflow.com/questions/57483/what-are-the-differences-between-a-pointer-variable-and-a-reference-variable), [GFG](https://www.geeksforgeeks.org/references-in-cpp/)

Related: [pointers](../c/pointers.md), [value categories](value-categories.md).

```cpp
int x;
int& r = x;               // lvalue reference to x
int&& rr = std::move(x);  // rvalue reference; `int&& rr = x;` does not compile
```

## Rules

1. A reference is an alias for an existing object.
2. It must be initialized when declared. `&` belongs to the declarator, not the type:
   - `int& a = x, b = y;` makes `b` a plain `int`
   - `int &a = x, &b = y;` declares two references
3. It cannot be rebound. `r = y` assigns to `x`.
4. A reference is not an object. `sizeof r` and `&r` give the size and address of the referred object. (The compiler may still store a pointer, for example for a reference member.)
5. No arrays of references, no pointers to references, no references to references.
6. Reference collapsing in templates and aliases: [cppreference](https://en.cppreference.com/w/cpp/language/reference#Reference_collapsing). `& &`, `& &&`, `&& &` give `&`; `&& &&` gives `&&`.
7. No null reference and no `void&`.

## Binding

| Reference | Binds to | Modify? |
| --- | --- | --- |
| `T&` | lvalues | yes |
| `const T&` | lvalues and rvalues | no |
| `T&&` | rvalues (prvalues and xvalues) | yes |

- A function returning `T&` makes the call an lvalue, so it can sit on the left of `=`.
- `const T&` and `T&&` bound **directly** to a temporary extend its lifetime to the reference's scope. `T&&` also allows modifying it.
- With both `const T&` and `T&&` overloads, rvalues pick `T&&`.

```cpp
void f(int& x);
void f(const int& x);
void f(int&& x);

int main() {
    int i = 1;
    const int ci = 2;

    f(i);             // f(int&)
    f(ci);            // f(const int&)
    f(3);             // f(int&&); f(const int&) if there were no && overload
    f(std::move(i));  // f(int&&)

    int&& x = 1;
    f(x);             // f(int&): a named rvalue reference is an lvalue
    f(std::move(x));  // f(int&&)
}
```

## Dangling references

Lifetime extension only works when a temporary binds directly to a local reference. It does not pass through function calls:

```cpp
const int& bad() { int v = 1; return v; }   // v dies on return: dangling
const int& id(const int& v) { return v; }
const int& r = id(42);                      // temporary dies at the end of the statement: dangling
```

## Usage

```cpp
void swap(int& x, int& y) { int tmp = x; x = y; y = tmp; }

// returns by value: increment(x, y) is not assignable
int increment(int& x, const int& y) { x += y; return x; }

// "returns" several values through out-parameters
void sin_cos(double rad, double& s, double& c) { s = sin(rad); c = cos(rad); }

// returns a reference: maximum(x, y) is assignable
int& maximum(int& x, int& y) { return x > y ? x : y; }

int main() {
    int x = 2, y = 5;
    swap(x, y);
    increment(x, y);
    maximum(x, y) = 100;   // sets whichever is larger

    double s, c;
    sin_cos(3.14159 / 2, s, c);
}
```
