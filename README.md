# bigd - C++

A personal repository for learning modern C++. See Notion as well for notes & references.

> NOTE: Most stuff is either copied or AI gen and mid quality. Hand written stuff is time consuming hence higher quality.

> Use https://cppreference.com and [CppCon](https://www.youtube.com/@CppCon/playlists) extensively.

Hoping to include NOT EXHAUSTIVELY:
- C++ Internals
- Basic DS stuff
- Systems stuff
- Common interview stuff

## Repository

```
books/              Reference books
                    - Scott meyers's modern/effective C++ is worth reading when have time
                    - Concurrency in action is a banger but idt it matters too much for UG SWE interns

notes/              Written notes (index: notes/README.md)
  language/         value categories, references, move semantics, RVO, type deduction, vtables, C++23
  memory/           malloc and page faults, operator new, smart pointers
  concurrency/      memory orders and locks, atomics and false sharing
  c/                C declaration syntax, pointers, IEEE 754

assets/             Images used by notes/

code/               Code and explainers

  concurrency/      Currently very simple DS (SPSC and MPMC ring bufs), memory ordering etc (IMP!)
  
  memory/           Mem allocation basics, placement/operator new etc, struct layout etc (BASIC BUT IMP!)
  
  polymorphism/     Virtual dispatch, CRTP, concepts, SFINAE (HEAVY AND IMP LATER!)
  
  prac/             Small experiments & implementation practice (FOR INTVWS!)

                    - LRU cache, stack, variant, serialization, move semantics, strings, order book, scheduling, etc.
  
  SOLID/            SOLID principles (NOT IMP - GG)
  
  stl-containers/   STL containers, adaptors, traits (IMP! ; GG)
  
  type-deduction-it1-2/  auto, decltype, template deduction (DECENT NOT THAT IMP!)
                    
  *.cpp             Misc standalone programs, some cses, some generic etc.

python/             Deep dive into python

    dis/            Understanding python bytecode disassembled (very advanced timepass)

cpp_interview_reference.html - generic AI-gen (GG)
oa_patterns_guide.html       - GG
itanium-cxx-abi.pdf          - cool fun stuff but too adv to read in the beniging; mostly meant for reference
sysv-abi-doc.pdf             - " "
```

More topics will be added as the repository grows.