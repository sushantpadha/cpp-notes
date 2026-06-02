solid_principles.md# SOLID Principles in Modern C++

A self-contained teaching file using an HTTP-like request pipeline as the domain. Read `solid_principles.cc` top to bottom — the code is the lesson.

**Build**: `g++ -std=c++20 solid_principles.cc -o solid && ./solid`

---

## The Principles

### S — Single Responsibility
A class should have one reason to change. In `bad_srp`, `RequestHandler` parses, logs, and writes to disk — three unrelated reasons to change. In `good_srp` these become `RequestParser`, `RequestLogger`, and `RequestHandler`: each class is isolated from the others' changes.

### O — Open/Closed
Code should be open for extension but closed for modification. In `bad_ocp`, adding a new compression algorithm means opening `compress()` and adding a branch — the function is never finished. In `good_ocp`, a `Compressor` concept defines the contract once; adding `ZstdCompressor` next week means writing a new type, never touching the existing code.

### L — Liskov Substitution
A subtype must be a valid substitute for its base type — no surprises. In `bad_lsp`, `ReadOnlyConnection` inherits `send()` but throws at runtime, breaking any caller that holds a `Connection*`. In `good_lsp`, `Readable` and `Writable` are separate concepts; `LogTailConnection` satisfies only `Readable` and never claims otherwise.

### I — Interface Segregation
Clients should not be forced to depend on methods they don't use. In `bad_isp`, every handler must implement `authenticate`, `rate_limit`, and `handle_body` even if it only cares about one. In `good_isp`, these become three narrow concepts — `Authenticator`, `RateLimiter`, `BodyHandler` — composed only at the call site that needs all three.

### D — Dependency Inversion
High-level modules should depend on abstractions, not concretions. In `bad_dip`, `Server` constructs a `FileLogger` internally — untestable, unswappable. In `good_dip`, `Server` is templated on any type satisfying the `Logger` concept and receives it by injection. In tests, pass a `NullLogger`; in prod, pass `FileLogger`. `Server` never changes.

---

## The Pattern

Each principle follows the same structure in the file:

```
bad_*   — naive implementation with the problem clearly present
good_*  — corrected version using C++20 concepts
```

C++20 concepts replace virtual interfaces throughout. This is idiomatic modern C++ — same compile-time contract enforcement, no vtable overhead, no inheritance hierarchies, readable error messages when a type fails to satisfy a concept.

---

## The Final Pipeline

`namespace pipeline` at the bottom assembles all five principles into one working example — a `RequestPipeline` templated on four independently injected, independently replaceable components. Each component satisfies exactly one narrow concept. The pipeline itself never changes when any component changes.

This is what SOLID looks like when it compounds: the whole system becomes a composition of small, stable, independently testable pieces.