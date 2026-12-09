# [btw] C declaration syntax

How to read a declaration like `void (*signal(int, void (*)(int)))(int);`. The rules follow operator precedence: the postfix `[]` (array) and `()` (function) bind tighter than the prefix `*` (pointer).

## Right-left rule

1. Find the **identifier** (the name being declared).
2. Look **right** for `[]` (array of) or `()` (function returning).
3. Look **left** for `*` (pointer to).
4. On hitting a closing `)`, finish everything inside the parentheses first, repeating steps 2 and 3, then continue outside.
5. Stop at the **type specifier** (`int`, `char`, `void`, ...).

## Clockwise/spiral rule

David Anderson's version of the same idea: start at the identifier and spiral clockwise, reading each token as you pass it.

`void (*signal(int sig, void (*func)(int)))(int);`

1. `signal` is a
2. (right) function taking an `int` and a pointer to a function taking `int` returning `void`,
3. (left) returning a pointer
4. (right, outside the parentheses) to a function taking an `int`
5. (left) returning `void`.

With an alias it reads much better:

```c
typedef void (*handler_t)(int);
handler_t signal(int sig, handler_t func);
```

## const

`const` applies to what is immediately on its left; if nothing is on its left, it applies to what is on its right.

```c
const int *p;        // pointer to const int    (same as int const *p)
int *const p;        // const pointer to int
const int *const p;  // const pointer to const int
```

See also [pointers](pointers.md).
