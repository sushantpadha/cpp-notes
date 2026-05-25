#include <memory>
#include <cstdlib>
#include <new>

// ===== PRIMITIVE C =====
void* p = malloc(100);        // raw bytes, no ctor called, returns nullptr on fail
void* p2 = calloc(10, 4);     // 10 * 4 bytes, zero-initialized
void* p3 = realloc(p, 200);   // resize — may move, may return nullptr (original untouched)
free(p3);                     // no dtor called. free(nullptr) is safe, noop

// ===== RAW C++ =====
int* a = new int;             // malloc + default init (indeterminate for int)
int* b = new int(5);          // malloc + value init = 5
int* c = new int[10];         // array, default init
int* d = new int[10]();       // array, zero init
delete a;                     // dtor + free. on nullptr: noop
delete[] c;                   // MUST match new[] — UB if you use delete

// mismatch:
int* x = new int[5];
delete x;                     // UB — use delete[]

// ===== NEW VARIANTS =====
// nothrow — returns nullptr instead of throwing bad_alloc
int* e = new(std::nothrow) int(5);
if (!e) { /* handle */ }

// placement new — construct INTO existing memory, no alloc
alignas(int) char buf[sizeof(int)];
int* f = new(buf) int(42);    // ctor called on buf, no malloc
f->~int();                    // must manually call dtor — no delete
// use case: custom allocators, arenas, shared memory

// operator new directly — just allocs, no ctor
void* raw = ::operator new(sizeof(int));
int* g = new(raw) int(5);     // placement new on top
g->~int();
::operator delete(raw);

// ===== SMART POINTERS — preferred =====
auto u = std::make_unique<int>(5);      // single object, sole ownership
auto ua = std::make_unique<int[]>(10);  // array
// u freed automatically when out of scope, dtor called
// cannot copy, only move

auto s = std::make_shared<int>(5);      // refcounted
auto s2 = s;                            // refcount=2
// freed when last shared_ptr dies
// make_shared: ONE allocation for object + control block (important)
// vs shared_ptr<int>(new int(5)): TWO allocations

std::weak_ptr<int> w = s;   // no ownership, no refcount increment
if (auto locked = w.lock()) { /* use locked */ }

// ===== CUSTOM ALLOCATORS =====
// STL containers take allocator template param
// default is std::allocator<T> which calls ::operator new

std::vector<int, std::allocator<int>> v;  // explicit (same as default)

// pool allocator pattern — pre-allocate big block, hand out chunks
struct PoolAlloc {
    char* pool;
    size_t offset = 0;
    PoolAlloc(size_t n) : pool((char*)malloc(n)) {}
    ~PoolAlloc() { free(pool); }
    void* alloc(size_t n) { 
        void* p = pool + offset; 
        offset += n; 
        return p; 
    }
    // no individual free — free entire pool at once
};
// use case: many small allocs, free all at once (arena/bump allocator)
// zero fragmentation, extremely fast alloc (just increment pointer)

// ===== ALIGNED ALLOCATION =====
// for SIMD types needing 16/32/64 byte alignment
void* ap = aligned_alloc(64, 256);   // C11 — alignment must divide size
free(ap);

int* ap2 = new(std::align_val_t{64}) int;  // C++17 aligned new
operator delete(ap2, std::align_val_t{64});

// ===== OVERRIDING GLOBAL NEW =====
void* operator new(size_t n) {
    void* p = malloc(n);
    if (!p) throw std::bad_alloc{};
    return p;
}
void operator delete(void* p) noexcept { free(p); }
// can use to: track allocations, redirect to pool, add guards

// ===== RAII WRAPPERS — idioms =====

// 1. unique_ptr with custom deleter
auto closer = [](FILE* f){ fclose(f); };
std::unique_ptr<FILE, decltype(closer)> fp(fopen("x.txt","r"), closer);

// 2. unique_ptr for malloc'd memory
struct Free { void operator()(void* p){ free(p); } };
std::unique_ptr<int, Free> mp((int*)malloc(sizeof(int)));

// 3. manual RAII struct
struct Arena {
    void* mem;
    Arena(size_t n) : mem(malloc(n)) { if(!mem) throw std::bad_alloc{}; }
    ~Arena() { free(mem); }
    Arena(const Arena&) = delete; // copy ctor deleted
    Arena(Arena&& o) noexcept : mem(o.mem) { o.mem = nullptr; } // move ctor
};

// ===== WHAT HAPPENS ON new FAILURE =====
// by default: throws std::bad_alloc
// can set new_handler — called before throw
std::set_new_handler([]{ 
    // log, free emergency reserve, or throw
    throw std::bad_alloc{};
});

// ===== DTOR CALL SUMMARY =====
int* raw  = new int(5);     delete raw;    // dtor + free
int* arr  = new int[5];     delete[] arr;  // dtor each + free
unique_ptr<int> u2(new int);               // dtor + free on scope exit
shared_ptr<int> s3(new int);               // dtor + free when refcount=0
void* pm  = malloc(4);      free(pm);      // NO dtor — just free
char  buf2[sizeof(int)];                   // placement: manual dtor required
new(buf2) int(5);
((int*)buf2)->~int();                      // explicit dtor call