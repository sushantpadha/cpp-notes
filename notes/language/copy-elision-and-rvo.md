# [summ] rvo and its ≠ elision

- **rvo ≠ elision, it happens before deciding to elide**
- `"return by value" != copy/move`

```cpp
return Big();   // prvalue
return b;       // named local
```

Different rules.

---

- `"return Big()"`

prvalue.

C++17:

```text
prvalue -> destination directly
```

Guaranteed.

No temporary. No move. No copy.

Works even if copy/move ctors are deleted.

---

- `"return b"`

named local. `b` remains **lvalue**. Not xvalue.

```text
try NRVO
else implicit move
else copy
```

NRVO optional.

Implicit move triggered by **(possibly parenthesized) id-expression** naming local automatic object.

```cpp
return b;
return (b);
```

qualify.

```cpp
return std::move(b);
return cond ? a : b;
```

do not.

---

- `"NRVO != implicit move"`

NRVO: reuse local as result object

```text
b == result object
```

implicit move: fallback if NRVO not taken

```text
b -> move -> result object
```

Separate rules.

Without NRVO:

```text
construct t
move t -> result object
result object materializes directly into destination
```

With NRVO:

```text
construct t directly as result object
result object materializes directly into destination
```

---

- `"return std::move(b)"`

```text
xvalue yes
NRVO no
move yes
```

NRVO disabled. Move forced. Usually pessimization.

- `"return cond ? a : b"`

```text
lvalue (if both lvalues)
NRVO no
implicit move no
```

Because not an id-expression.

---

- `"URVO"` = old name for prvalue return elision.

```cpp
return T();
```

Post-C++17 not optimization; semantics. Mandatory.

---

- `"function return type determines value category of f()"`

```cpp
T f();    // f() prvalue
T& f();   // f() lvalue
T&& f();  // f() xvalue
```

Inside:

```cpp
return b;
```

`b` still lvalue.

Outside:

```cpp
f()
```

depends only on return type.

---

- `"NRVO decided in callee"`

Caller only determines destination:

```cpp
auto x = f();   // x
g(f());         // g param
return f();     // caller return slot
```

NRVO eligibility unchanged.

---

- `"Storage != object"`

Caller may allocate storage first.

Object exists only after construction completes.

If ctor throws:

- storage may exist
- object may not

---

- Large returns lower as hidden **sret**:

```cpp
void f(Big* out);
```

SysV:

```text
rdi = out
rax = out
```

ABI detail only.

---

- Constructors are normal functions:

```cpp
Big::Big(this)
Big::Big(this, Big&&)
```

SysV:

```text
rdi = this
rsi = source
```

---

- Destructor count:

With elision:

```text
1 construct
1 destroy
```

Without:

```text
construct local
move/copy
destroy local
destroy result
```

---

- **decltype(auto) shenanigans**
    - `decltype(auto)` = `decltype(return-expression)` exactly.
    - `"decltype(x) != decltype((x))"`

```cpp
decltype(x)   -> T
decltype((x)) -> T&
```

if `x` is lvalue.

```cpp
decltype(auto) f() {
    int x;
    return x;
}
```

→ `int f()`

safe.

```cpp
decltype(auto) g() {
    int y;
    return (y);
}
```

→ `int& g()`

dangling.

UB.

`"unparenthesized id-expression => declared type"`

Everything else preserves value category.

That one rule explains the whole trap.
