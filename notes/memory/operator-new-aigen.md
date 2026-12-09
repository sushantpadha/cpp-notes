# Summary for intvws and shit

```c++
// ===== WHY INTERVIEWERS ASK THIS =====

// 1. SHOWS YOU UNDERSTAND THE ABSTRACTION LAYERS
// most devs think "new = malloc". knowing the layers signals depth:
// your code          → new expression
// compiler           → operator new + placement new
// operator new       → malloc (by default)
// malloc             → brk() / mmap() syscall
// kernel             → physical page mapping

// 2. COMMON INTERVIEW QUESTIONS IT DIRECTLY ANSWERS =====

// Q: "how would you track all heap allocations in a codebase?"
void* operator new(size_t n) {
    log_alloc(n, __builtin_return_address(0));  // caller's address
    return malloc(n);
}
// A: override global operator new - one place, catches everything

// Q: "how would you implement a memory pool for a hot path?"
struct MsgPool {
    void* operator new(size_t) { return pool.alloc(); }
    void  operator delete(void* p) noexcept { pool.free(p); }
    static Pool pool;
};
// A: class-level operator new - zero malloc in hot path

// Q: "why might malloc be unacceptable in a trading system?"
// - malloc takes a lock (thread contention)
// - malloc has unpredictable latency (may call brk/mmap)
// - malloc may trigger page fault (new page from OS)
// - any of these = microseconds of jitter = missed trade
// A: replace with pool allocator via operator new override

// Q: "whats the difference between new and malloc"
// malloc: raw bytes, no ctor, returns void*, no exceptions
// new: operator new (bytes) + ctor, returns typed ptr, throws bad_alloc
// knowing the desugaring answers this precisely

// 3. SYSTEMS DESIGN RELEVANCE =====

// memory allocator IS a systems problem:
// - fragmentation: lots of alloc/free → holes → can't satisfy large alloc
// - false sharing: two threads' allocations on same cache line → contention
// - heap contention: malloc uses mutex → bottleneck under thread load
// - NUMA: malloc may give you memory on wrong NUMA node → slow cross-socket access

// knowing operator new lets you solve these:
struct NUMAAware {
    void* operator new(size_t n) {
        return numa_alloc_local(n);  // allocate on current CPU's NUMA node
    }
};

// 4. DIRECTLY RELEVANT TO YOUR TARGETS =====

// HFT (Jump, IMC, HRT):
// - zero dynamic allocation in hot path is standard practice
// - pre-allocate pools per object type at startup
// - operator new override is HOW you enforce this
// - if you say "I'd use a pool allocator" they WILL ask how you'd implement it

// systems SWE (OS, infra, games):
// - custom allocators for specific allocation patterns
// - arena allocator for request-scoped memory (web servers)
// - slab allocator (Linux kernel) - same idea as pool allocator
// - understanding operator new = understanding how kernel allocators map to userspace

// 5. WHAT TO ACTUALLY SAY IN INTERVIEW =====
// don't recite all of this
// if asked about performance / memory:
// "in a hot path I'd pre-allocate a pool and override operator new
//  for that type - eliminates malloc latency and fragmentation entirely.
//  sized delete in C++14 makes this cleaner since the allocator doesn't
//  need to store size metadata separately."
// that one answer demonstrates: allocator knowledge, C++14 awareness,
// performance intuition, practical applicability. that's the signal.
```
