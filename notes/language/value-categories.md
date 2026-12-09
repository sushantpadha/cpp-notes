# [summ] Value categories and parameter types

Reference: [cppreference: value categories](https://en.cppreference.com/w/cpp/language/value_category)

## The model

Every expression has two independent properties:

- **has identity?** It refers to a particular object (you can tell whether two expressions name the same one). Roughly "has an address", though you cannot write `&std::move(x)`.
- **movable?** Its resources may be stolen.

|  | has identity | no identity |
| --- | --- | --- |
| **not movable** | lvalue | (impossible) |
| **movable** | xvalue | prvalue |

- lvalue + xvalue = **glvalue** (has identity)
- xvalue + prvalue = **rvalue** (movable)

```
        expression
       /          \
   glvalue        rvalue
   /    \        /     \
lvalue  xvalue  xvalue  prvalue
```

xvalue ("eXpiring value") sits in both trees: it has a location but you are done with it.

## Which expressions are which

| Category | Examples |
| --- | --- |
| lvalue | a variable, function or data member name; `*p`; `++a`, `--a`; `a = b`, `a += b`; a call returning `T&`; a string literal |
| prvalue | literals other than string literals (`5`, `true`, `nullptr`); `a++`, `a--`; arithmetic, logical and comparison expressions; `&a`; a call returning `T` by value; `T()` |
| xvalue | `std::move(x)`; a call returning `T&&`; `static_cast<T&&>(x)`; a member of an rvalue object (`std::move(s).name`) |

```cpp
int x = 5;      // x: lvalue. 5: prvalue
std::move(x);   // xvalue: still x, but flagged movable
f();            // prvalue if f returns string, xvalue if it returns string&&
```

## Why xvalue exists

You need a way to say "this thing has a location, but I am done with it, steal from it". That is `std::move`: it moves nothing, it only casts an lvalue to an xvalue. The move constructor then gets picked because an xvalue is an rvalue.

## Why rvalue references exist

Before C++11 there was only copying. Given `void f(string s)`, calling `f(make_string())` copied a temporary that was about to die.

`string&&` lets you overload for "the caller passes something expiring":

```cpp
void f(const string& s);  // binds lvalues and rvalues, read-only
void f(string&& s);       // binds rvalues only, may steal from s
```

The `&&` overload wins for rvalues. Inside, `std::move(s)` passes the buffer on.

## Nuances

**A named rvalue reference is an lvalue.** `&&` in the signature means "I accept rvalues"; inside the body the parameter has a name, so it is an lvalue. Move it again to pass the rvalue-ness on.

```cpp
void f(string&& s) {
    g(s);             // g sees an lvalue: copies
    g(std::move(s));  // g sees an rvalue: moves
}

string&& r = std::move(s);  // r is an lvalue
string t1 = r;              // copies
string t2 = std::move(r);   // moves
```

**Forwarding reference is not an rvalue reference.**

```cpp
void f(string&& s);     // rvalue reference: binds rvalues only
template <typename T>
void g(T&& s);          // forwarding reference: binds anything
```

`T` deduces as `string&` for lvalues (so `string& &&` collapses to `string&`) and `string` for rvalues. Use `std::forward<T>(s)`, not `std::move(s)`, to keep the caller's category.

**Reference collapsing.** Anything combined with `&` gives `&`. Only `&&` + `&&` gives `&&`.

## Examples

```cpp
string a = "hello";       // string(const char*)
string b = a;             // a is an lvalue: copy ctor, deep copy
string c = std::move(a);  // xvalue: move ctor steals a's buffer; a is valid but unspecified (empty in practice)
string d = "world";       // string(const char*) builds d directly (C++17: no temporary, no move)
string e = a + b;         // operator+ returns a prvalue; C++17 builds e from it directly, no move
string f;                 // default ctor

f = b;                    // copy assignment
f = std::move(b);         // move assignment, b now empty

void take(string&& s);
take(std::move(c));       // binds to &&, no ctor runs; inside take, s is an lvalue
```

Pattern: **lvalue → copy, xvalue → move, prvalue → built in place (C++17)**. `std::move` never runs a constructor; it changes the category so the right overload is picked.

## Parameter types as intent

How the function wants to treat the caller's object:

| Parameter | Intent |
| --- | --- |
| `T&` | borrow mutable: "I will modify your object" |
| `const T&` | borrow read-only: "I only observe it" |
| `T&&` | borrow expiring: "I may steal from it" |
| `T` | own: "give me my own object" (caller copies or moves in) |
| `U&&` (deduced) | forward: "keep exactly what you gave me" |

Type tools:

- `auto`: infer and decay (drops references and top-level `const`)
- `decltype(expr)`: the exact type of an expression, with reference rules by category
- `decltype(auto)`: return exactly what the expression gives (forwarding wrappers)
- `std::declval<T>()`: pretend you have a `T` in unevaluated contexts

Golden rule: **named variables are lvalues**, even when their type is `T&&`. That explains half of move-semantics confusion.

See also [references](references.md), [move semantics](move-semantics.md), [type deduction](type-deduction.md).
