# C / C++ notes

Written notes for this repo. Runnable code and the explainers that go with specific programs (polymorphism, STL containers, SOLID) live in [`code/`](../code); see the [repo README](../README.md). OS, Linux and general concurrency stay in `notes/systems/`.

> **How I learn a feature**
> 1. Read the user-facing definition/declaration on cppreference
> 2. Generate small labs/examples with Claude
> 3. Then look up the internals (CppCon talks are the best source)

Tags in titles: **[summ]** summary, **[deep]** deep dive into internals, **[cppcon]** notes on a talk, **[btw]** short aside.

## Language

- [value categories and parameter types](language/value-categories.md): lvalue/xvalue/prvalue, `std::move`, forwarding references
- [references](language/references.md): rules, binding, lifetime extension, dangling
- [move semantics](language/move-semantics.md): rule of 0/3/5/4½, copy-and-swap
- [copy elision and RVO](language/copy-elision-and-rvo.md): guaranteed elision, NRVO vs implicit move, sret
- [type deduction](language/type-deduction.md): template and `auto` rules, the `decltype(auto)` trap
- [inheritance and vtables](language/inheritance-and-vtables.md): Itanium layout, thunks, casts, destructor variants
- [operator precedence](language/operator-precedence.md)
- [C++20 and C++23](language/cpp20-and-cpp23.md): what I use and what changed

## Memory

- [malloc and page faults](memory/malloc-and-page-faults.md): brk/mmap, demand paging, allocator failure modes
- [operator new](memory/operator-new.md): the allocation layers, pools, interview answers
- [smart pointers](memory/smart-pointers.md)

## Concurrency

- [memory orders and locks](concurrency/memory-orders-and-locks.md): relaxed to seq_cst, mutex/spinlock/cv/semaphore, costs
- [atomics and false sharing](concurrency/atomics-and-false-sharing.md)

## C

- [declaration syntax](c/declaration-syntax.md): right-left and spiral rules
- [pointers](c/pointers.md)
- [IEEE 754](c/ieee-754.md)

## Tooling (in the systems notes)

- [godbolt and flags](../../systems/notes/tooling/godbolt-and-flags.md), [assembly, gdb etc](../../systems/notes/tooling/assembly-gdb.md), [godbolt benchmarks](../../systems/notes/tooling/godbolt-benchmarks.md)

## Open topics

- STL iterators, algorithms and ranges
- Operator overloading: ADL vs ordinary lookup, templated versions, free vs inline friends
- Coroutines

## Resources

- [cppreference](https://en.cppreference.com/), [learncpp](https://learncpp.com/)
- [CppCon playlists](https://www.youtube.com/@CppCon/playlists)
- [C++ Core Guidelines](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines) (Bjarne + Herb)
- C++23 Best Practices (Jason Turner)
