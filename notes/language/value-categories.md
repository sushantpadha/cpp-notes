# [summ] value categories & parameter types

**Value categories - the deep model:**

Every expression has two independent properties:

- **has identity?** - does it have a memory address you can take
- **movable?** - can its resources be stolen

That gives the grid:

|  | has identity | no identity |
| --- | --- | --- |
| **not movable** | lvalue | (impossible) |
| **movable** | xvalue | prvalue |

lvalue + xvalue together = **glvalue** (has identity).
xvalue + prvalue together = **rvalue** (movable).

```
        expression
       /          \
   glvalue        rvalue
   /    \        /     \
lvalue  xvalue  xvalue  prvalue
```

xvalue is in both trees. That's the insight - it's the intersection. "eXpiring value."

---

**Concrete:**

`int x = 5` - `x` is lvalue (has address, not movable by default)
`5` - prvalue (no address, temporary, movable)
`std::move(x)` - xvalue (has address - it's still x - but flagged movable)
`func()` returning `string` - prvalue
`func()` returning `string&&` - xvalue

---

**Why xvalue exists:**

You need a way to say "this thing has a location in memory but I'm done with it, steal from it." That's exactly `std::move` - it doesn't move anything, it just recategorizes an lvalue as an xvalue. The move constructor then fires because it sees an rvalue (xvalue is rvalue).

---

**Why rvalue references exist:**

Before C++11: only one way to pass - copy. Expensive for strings, vectors, anything heap-allocated.

The problem: given `void f(string s)`, passing a temporary `f("hello")` copies the temporary into `s` even though the temporary is about to die. Wasteful.

`string&&` lets you overload specifically for "caller is passing something expiring":

```cpp
void f(const string& s);  // binds lvalues + rvalues, can't modify
void f(string&& s);        // binds rvalues only - can steal from s
```

Compiler picks `string&&` overload when argument is rvalue. Inside, you can `std::move(s)` to steal its buffer.

---

**Nuances:**

**Rvalue ref parameter is itself an lvalue inside the function:**

```cpp
void f(string&& s) {
    // s is lvalue here - it has a name, has address
    // to forward its rvalue-ness: std::move(s)
    g(std::move(s));  // now g sees rvalue
}
```

This trips everyone up. `&&` in the signature means "I accept rvalues." Inside the body, the parameter is an lvalue. You have to `move` it again to pass rvalue-ness along.

**Forwarding reference vs rvalue reference - different things:**

```cpp
void f(string&& s);     // rvalue ref - only binds rvalues
template<typename T>
void g(T&& s);          // forwarding ref - binds ANYTHING
```

`T&&` in a template is not an rvalue ref. It's a forwarding ref (universal ref in Meyers' terms). T deduces as `string&` for lvalues (ref collapsing gives `string& &&` = `string&`), as `string` for rvalues. Use `std::forward<T>(s)` not `std::move(s)` to preserve the original category.

**Ref collapsing rules** (only rule you need):
anything + `&` = `&`. Only `&& + &&` = `&&`.

**Named rvalue ref = lvalue:**

```cpp
string&& r = std::move(s);  // r is lvalue - it has a name
string t = r;               // COPIES - r is lvalue
string t = std::move(r);    // moves - explicitly cast again
```

## EXAMPLES

```cpp
string a = "hello";           // a: lvalue. ctor: string(const char*) - constructs from literal

string b = a;                 // a: lvalue. b: lvalue. ctor: copy ctor - deep copies heap buffer

string c = std::move(a);      // std::move(a): xvalue. ctor: move ctor - steals a's buffer
                              // a is now valid but empty

string d = "world";           // ctor: string(const char*) builds d directly
                              // C++17: guaranteed elision, no temporary, no move

string e = a + b;             // a+b: prvalue (operator+ returns by value)
                              // C++17: e is built directly from it, no move

string f;                     // f: lvalue. ctor: default ctor - empty string

f = b;                        // b: lvalue. operator=: copy assignment - deep copies

f = std::move(b);             // std::move(b): xvalue. operator=: move assignment - steals
                              // b now empty

void take(string&& s);
take(std::move(c));           // std::move(c): xvalue - binds to &&
                              // inside take: s is lvalue (it has a name)
                              // no ctor fired yet - s is just a ref to c's data
```

Key pattern: **xvalue → move ctor. lvalue → copy ctor. prvalue → built in place (C++17).** `std::move` never fires a ctor itself - it just recategorizes so the right overload gets picked.

---

## Parameter types as intent

Think of C++ parameter types as **intent encoded in types**: how you want to interact with the caller's object (borrow, own, steal, or preserve).

- `T&` → **borrow mutable** ("I will modify your object")
- `const T&` → **borrow read-only** ("I only need to observe it")
- `T&&` → **borrow expiring** ("I may steal/move from it")
- `T` → **own** ("Give me my own copy/object")
- `U&&` (deduced) → **forward** ("Preserve exactly what you gave me")

Type machinery:

- `auto` → **infer and decay** (drops refs/top-level const)
- `decltype(expr)` → **inspect the exact type of an expression** (preserves refs/const/value category rules)
- `decltype(auto)` → **return exactly what the expression returns** (great for forwarding wrappers)
- `std::declval<T>()` → **pretend you have a `T`** (type computation only, no object exists)

Golden rule: **named variables are always lvalues**, even if their type is `T&&`. That explains half of move-semantics confusion.
