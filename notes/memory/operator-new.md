# operator new

Interview summary. Code: [`code/memory/operator-new.cpp`](../../code/memory/operator-new.cpp), [`code/memory/alloc.cpp`](../../code/memory/alloc.cpp). Below the allocator: [malloc and page faults](malloc-and-page-faults.md).

## The layers

Most people think `new` = `malloc`. Knowing the layers signals depth:

```
your code     new T(args)
compiler      void* p = operator new(sizeof(T));  then  ::new (p) T(args)   (placement new runs the ctor)
operator new  malloc (by default)
malloc        brk() / mmap() syscalls, rarely
kernel        maps physical pages on first touch
```

## Questions it answers

**How would you track all heap allocations?** Replace the global `operator new`: one place catches everything.

```cpp
void* operator new(std::size_t n) {
    log_alloc(n, __builtin_return_address(0));  // caller's address
    if (void* p = std::malloc(n)) return p;
    throw std::bad_alloc{};
}
```

**How would you implement a memory pool for a hot path?** Class-level `operator new`/`delete`: no `malloc` on the hot path.

```cpp
struct Msg {
    static void* operator new(std::size_t)        { return pool.alloc(); }
    static void  operator delete(void* p) noexcept { pool.free(p); }
    static Pool pool;
};
```

**Why might malloc be unacceptable in a trading system?**
- it can take a lock (thread contention);
- its latency is unpredictable (it may call `brk`/`mmap`);
- fresh memory page-faults on first touch.

Any of these is microseconds of jitter. Replace it with a pool allocator behind an `operator new` override.

**What is the difference between `new` and `malloc`?**

| | `malloc` | `new` |
| --- | --- | --- |
| Returns | `void*`, raw bytes | typed pointer |
| Constructor | no | yes (`operator new` + ctor) |
| Failure | `nullptr` | throws `std::bad_alloc` |
| Customizable | no | per class or globally |

## Systems view

An allocator is a systems problem:
- **fragmentation**: many alloc/free cycles leave holes, so a large request cannot be met;
- **false sharing**: two threads' objects on one cache line;
- **heap contention**: a mutex under heavy thread load;
- **NUMA**: memory on the wrong node means slow cross-socket access.

`operator new` is where you fix these, e.g. a NUMA-local class allocator:

```cpp
struct NumaAware {
    static void* operator new(std::size_t n) { return numa_alloc_local(n); }
    static void  operator delete(void* p, std::size_t n) noexcept { numa_free(p, n); }
};
```

Where it shows up:
- **HFT**: no dynamic allocation on the hot path; pools per object type are allocated at startup, and `operator new` overrides enforce it. Say "pool allocator" and expect to be asked how.
- **Systems/infra/games**: arena allocators for request-scoped memory, slab allocators in the Linux kernel (same idea as a pool).

## What to say in an interview

Do not recite all this. If asked about performance or memory:

> "On a hot path I'd pre-allocate a pool and override `operator new` for that type. That removes malloc latency and fragmentation. Sized delete (C++14) helps because the allocator doesn't have to store the size itself."

That covers allocator knowledge, C++14 awareness, performance intuition and practicality.
