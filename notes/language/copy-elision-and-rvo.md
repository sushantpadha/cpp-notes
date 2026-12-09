# [summ] Copy elision and RVO

Reference: [cppreference: copy elision](https://en.cppreference.com/w/cpp/language/copy_elision)

Two different kinds of return look alike but follow different rules:

```cpp
return Big();   // prvalue
return b;       // named local
```

## `return Big()`: prvalue, guaranteed elision

Since C++17 a prvalue is not a temporary. It initializes the destination directly: no temporary, no move, no copy. This works even when the copy and move constructors are deleted. "URVO" (unnamed RVO) is the old name; since C++17 it is language semantics, not an optimization.

## `return b`: named local

`b` is still an lvalue. When the return operand is a (possibly parenthesized) id-expression naming a local automatic object, the compiler tries, in order:

```
NRVO  ->  else implicit move  ->  else copy
```

- **NRVO** (optional): build `b` directly in the result object, so `b` *is* the result object. One construction, one destruction.
- **Implicit move**: a fallback when NRVO is not taken. `b` is treated as an rvalue, so the move ctor runs. `b` and the result are separate objects.

These are separate rules. NRVO is elision; implicit move is overload resolution.

| Return statement | Category | NRVO? | Implicit move? |
| --- | --- | --- | --- |
| `return b;`, `return (b);` | lvalue | maybe | yes |
| `return std::move(b);` | xvalue | no | (explicit move) |
| `return cond ? a : b;` | lvalue | no | no: not an id-expression, so it copies |
| `return Big();` | prvalue | n/a, guaranteed elision | n/a |

`return std::move(b);` turns off NRVO and forces a move. Usually a pessimization.

## Who decides what

- The **callee's return statement** decides NRVO.
- The **caller** only decides the destination:

```cpp
auto x = f();   // x
g(f());         // g's parameter
return f();     // the caller's own result slot
```

- The **return type** decides the category of the call expression, not the return statement:

```cpp
T f();    // f() is a prvalue
T& f();   // f() is an lvalue
T&& f();  // f() is an xvalue
```

Inside `f`, `return t;` still names an lvalue `t`; outside, `f()` is a prvalue if the return type is `T`.

## Without vs with NRVO

```
without NRVO                         with NRVO
construct t                          construct t directly as the result object
move t -> result object              result object materializes in the destination
destroy t
result object materializes in the destination
```

Destructor count: with elision, 1 construct + 1 destroy. Without, construct local, move or copy, destroy local, destroy result.

## Storage is not the object

The caller may allocate storage first. The object only exists once its constructor finishes. If the constructor throws, the storage exists but the object never did.

## ABI view (SysV x86-64)

- Large return values are lowered to a hidden **sret** pointer: `T f()` becomes roughly `void f(T* out)` with `rdi = out`, and `rax = out` on return.
- Constructors are ordinary functions taking `this`: `Big::Big(Big* this)`, `Big::Big(Big* this, Big&& src)` with `rdi = this`, `rsi = src`.

See also [move semantics](move-semantics.md), [type deduction](type-deduction.md) for the `decltype(auto)` return trap.
