# C / C++

My C and C++ notes. Code is in [code/](../code), see the [repo README](../README.md). For OS and concurrency, see the [systems notes](../../systems/README.md).

> **How I learn a feature**
> 1. Read the user-facing definition/declaration on cppreference
> 2. Generate small labs/examples with Claude
> 3. Then look up the internals (CppCon talks are the best source)

## Notes

- [what version i use](language/cpp20-and-cpp23.md)
- [[summ] value categories & parameter types](language/value-categories.md)
- [[summ] move semantics](language/move-semantics.md)
- [[summ] rvo and its ≠ elision](language/copy-elision-and-rvo.md)
- [[deep] inheritance](language/inheritance-and-vtables.md)
- [[cppcon] atomics](concurrency/atomics-and-false-sharing.md)
- [references](language/references.md)
- [smart ptrs](memory/smart-pointers.md)
- C: [pointers](c/pointers.md), [IEEE 754](c/ieee-754.md)
- AI gen: [type deduction](language/type-deduction-aigen.md), [malloc and page faults](memory/malloc-and-page-faults-aigen.md), [operator new](memory/operator-new-aigen.md), [memory orders and locks](concurrency/memory-orders-and-locks-aigen.md)
- Tooling: [godbolt and flags](../../systems/notes/tooling/godbolt-and-flags.md), [assembly, gdb etc](../../systems/notes/tooling/assembly-gdb.md), [godbolt benchmarks](../../systems/notes/tooling/godbolt-benchmarks.md)

## Open topics

- STL iterators, algorithms and ranges
- Operator overloading: ADL vs ordinary lookup, templated versions, free vs inline friends
- Memory model and concurrency (start from [cppcon] atomics)
- Rule of 0/3/5 is really "rule of 4": use the copy/move-and-swap idiom

## Resources

- [cppreference](https://en.cppreference.com/), [learncpp](https://learncpp.com/)
- [CppCon playlists](https://www.youtube.com/@CppCon/playlists)
- [C++ Core Guidelines](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines) (Bjarne + Herb)
- C++23 Best Practices (Jason Turner)
