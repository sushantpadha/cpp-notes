// operator new is just a FUNCTION that allocates raw memory
// it's what the compiler calls when you write "new T"

// the expression:
Foo* p = new Foo(args);
// desugars to:
void* raw = operator new(sizeof(Foo));   // 1. allocate raw bytes
Foo* p = new(raw) Foo(args);             // 2. placement new — call ctor
// delete p desugars to:
p->~Foo();                               // 1. call dtor
operator delete(p);                      // 2. free raw bytes

// so operator new != new expression
// operator new = just malloc equivalent (no ctor)
// new expression = operator new + placement new (ctor)

// ===== THE GLOBAL ONES =====
void* operator new(size_t n);            // called by: new T
void* operator new[](size_t n);          // called by: new T[]
void  operator delete(void* p);          // called by: delete p
void  operator delete[](void* p);        // called by: delete[] p

// ===== WHY OVERRIDE =====

// 1. tracking/profiling
static size_t total = 0;
void* operator new(size_t n) {
    total += n;
    void* p = malloc(n);
    if (!p) throw std::bad_alloc{};
    return p;
}
void operator delete(void* p) noexcept {
    free(p);  // can't easily subtract — need header trick
}

// 2. redirect to pool/arena
void* operator new(size_t n) {
    return my_pool.alloc(n);  // bypass system allocator entirely
}

// 3. add guard bytes for debugging
void* operator new(size_t n) {
    void* p = malloc(n + 16);  // extra bytes before/after
    // write magic value, check on delete for overwrites
    return (char*)p + 8;
}

// ===== CLASS-LEVEL OVERRIDE =====
// more common than global — scoped to one type
struct Foo {
    void* operator new(size_t n) {
        std::cout << "Foo alloc\n";
        return ::operator new(n);   // :: = call global, avoid recursion
    }
    void operator delete(void* p) noexcept {
        std::cout << "Foo free\n";
        ::operator delete(p);
    }
};
Foo* f = new Foo;   // calls Foo::operator new, not global
delete f;           // calls Foo::operator delete

// ===== SIZED DELETE (C++14) =====
// compiler now passes size to delete — enables faster allocators
void operator delete(void* p, size_t n) noexcept {
    my_pool.free(p, n);  // allocator knows size without storing it
}
// became common C++14 — before that, allocators had to store size in header

// ===== WHEN DID THIS BECOME COMMON =====
// operator new overrideable since C++98 — always been in the standard
// but practically:
// pre-2000s:  mostly ignored, malloc was king, C++ still maturing
// 2000s:      game dev + embedded started using it heavily (no GC, tight memory)
// 2010s:      HFT firms — custom allocators to eliminate malloc latency
//             jemalloc / tcmalloc emerged as drop-in global replacements
// C++14:      sized delete — made custom allocators meaningfully faster
// C++17:      aligned new — operator new(size_t, align_val_t) — SIMD types
// now:        standard practice in any perf-sensitive C++ codebase
//             game engines (Unreal has entire allocator subsystem)
//             HFT (pool allocators per message type, zero malloc in hot path)

// ===== TCMALLOC / JEMALLOC =====
// don't override operator new — replace malloc at link time
// LD_PRELOAD=libtcmalloc.so ./foo
// or link with -ltcmalloc
// tcmalloc: per-thread caches — no lock contention on alloc in hot path
// jemalloc: better fragmentation behavior, used by Firefox, Facebook
// both are drop-in — no code changes needed