# C++ operator precedence

Reference: [cppreference: operator precedence](https://en.cppreference.com/w/cpp/language/operator_precedence). Highest first.

| # | Operators | Name | Associativity |
| --- | --- | --- | --- |
| 1 | `a::b` | Scope resolution | Left |
| 2 | `a++` `a--` `f()` `a[]` `.` `->` `T()` `T{}` | Postfix, call, subscript, member access, functional cast | Left |
| 3 | `++a` `--a` `+a` `-a` `!` `~` `(T)a` `*a` `&a` `sizeof` `co_await` `new` `delete` | Prefix, unary, C-style cast, dereference, address-of | Right |
| 4 | `.*` `->*` | Pointer to member | Left |
| 5 | `*` `/` `%` | Multiplicative | Left |
| 6 | `+` `-` | Additive | Left |
| 7 | `<<` `>>` | Shift | Left |
| 8 | `<=>` | Three-way comparison (C++20) | Left |
| 9 | `<` `<=` `>` `>=` | Relational | Left |
| 10 | `==` `!=` | Equality | Left |
| 11 | `&` | Bitwise AND | Left |
| 12 | `^` | Bitwise XOR | Left |
| 13 | `\|` | Bitwise OR | Left |
| 14 | `&&` | Logical AND | Left |
| 15 | `\|\|` | Logical OR | Left |
| 16 | `a ? b : c` `throw` `co_yield` `=` `+=` `-=` `*=` `/=` `%=` `<<=` `>>=` `&=` `^=` `\|=` | Conditional, throw, assignment | Right |
| 17 | `,` | Comma | Left |

Traps:

- `*p++` is `*(p++)`: postfix binds tighter than prefix `*`.
- `a & mask == 0` is `a & (mask == 0)`: bitwise operators bind looser than comparisons.
- `a << 1 + b` is `a << (1 + b)`.
- `cout << a < b` does not compile as intended: `<<` binds tighter than `<`.
