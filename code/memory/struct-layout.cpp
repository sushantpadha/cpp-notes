// ===== alignof =====
// returns alignment requirement of a type — size_t, compile time constant

alignof(char)      // 1  — can sit at any address
alignof(short)     // 2  — address must be multiple of 2
alignof(int)       // 4
alignof(double)    // 8
alignof(void*)     // 8  on 64-bit

struct Foo { char a; int b; };
alignof(Foo)       // 4 — alignment of largest member

// ===== WHY ALIGNMENT EXISTS =====
// CPU reads memory in aligned chunks (cache lines, 64 bytes)
// misaligned access: either hardware exception (ARM, older x86)
// or silently works but costs extra cycles (modern x86 — spans two cache lines)
// so compiler inserts padding to ensure natural alignment

struct Bad {
    char a;    // offset 0, size 1
               // 3 bytes padding — int needs align 4
    int  b;    // offset 4, size 4
    char c;    // offset 8, size 1
               // 3 bytes padding — struct size must be multiple of alignof(Foo)=4
};
// sizeof(Bad) = 12

struct Good {
    int  b;    // offset 0
    char a;    // offset 4
    char c;    // offset 5
               // 2 bytes padding
};
// sizeof(Good) = 8

// ===== alignas =====
// FORCE a specific alignment — must be power of 2, >= natural alignment

alignas(16) int x;           // x sits at 16-byte boundary
alignas(64) int y;           // y sits at cache line boundary — no false sharing

struct alignas(16) Vec4 {
    float data[4];           // 4*4 = 16 bytes, aligned to 16 — SIMD ready
};
static_assert(alignof(Vec4) == 16);
static_assert(sizeof(Vec4)  == 16);

// alignas on member:
struct Foo2 {
    char a;
    alignas(8) int b;        // b forced to 8-byte alignment
                             // 7 bytes padding before b
};
// sizeof(Foo2) = 16

// alignas less than natural alignment — ERROR
struct Bad2 {
    alignas(1) int x;        // ERROR — int needs 4, can't force less
};

// ===== std::aligned_storage (C++11, deprecated C++23) =====
// raw buffer with guaranteed alignment — for placement new

alignas(alignof(int)) char buf[sizeof(int)];  // manual version
new(buf) int(42);
((int*)buf)->~int();

// old way:
std::aligned_storage<sizeof(int), alignof(int)>::type buf2;
// just use alignas directly now

// ===== std::align =====
// given a buffer, find first aligned pointer within it

void* ptr = raw_buffer;
size_t space = buffer_size;
void* aligned = std::align(alignof(Vec4), sizeof(Vec4), ptr, space);
// ptr and space updated — aligned points to first valid location
// returns nullptr if impossible

// ===== CACHE LINE ALIGNMENT — practical use =====
// two threads writing different variables on same cache line = false sharing
// cache line ping-pongs between cores even though logically independent

struct alignas(64) ThreadData {  // 64 = typical cache line size
    int counter;
    // padded to 64 bytes — owns its cache line entirely
};
ThreadData td[NUM_THREADS];     // each thread's data on separate cache line
// without alignas(64): td[0] and td[1] might share a cache line — contention

// ===== SIMD ALIGNMENT =====
// SSE:  needs 16-byte alignment
// AVX:  needs 32-byte alignment
// AVX512: needs 64-byte alignment

alignas(32) float vec[8];       // AVX ready
// misaligned SIMD load = segfault or perf penalty depending on instruction used
// _mm256_load_ps  — requires 32-byte alignment, segfaults if not
// _mm256_loadu_ps — unaligned, slower, no segfault

// ===== NEW WITH ALIGNMENT (C++17) =====
// operator new didn't respect alignas before C++17 — silent bug
struct alignas(32) Foo3 { float data[8]; };
Foo3* p = new Foo3;   // pre C++17: no guarantee of 32-byte alignment
                      // C++17+: operator new(size, align_val_t{32}) called automatically

// ===== CHECKING AT COMPILE TIME =====
static_assert(sizeof(Good)  == 8);
static_assert(alignof(Vec4) == 16);
static_assert(offsetof(Bad, b) == 4);  // offsetof — byte offset of member
// offsetof only valid for standard-layout types (no virtual, no private members mixed with public)

// ===== QUICK MENTAL ALGORITHM for sizeof =====
// 1. largest alignof(member) = struct's alignment requirement
// 2. lay members left to right, insert padding before each so address % alignof(member) == 0
// 3. pad end so sizeof % alignof(struct) == 0

struct X { char a; double b; int c; char d; };
// a:  offset 0  (align 1)
// 7 bytes padding
// b:  offset 8  (align 8)
// c:  offset 16 (align 4)
// d:  offset 20 (align 1)
// 3 bytes padding (sizeof must be multiple of 8)
// sizeof(X) = 24

struct XGood { double b; int c; char a; char d; };
// b:  offset 0  (align 8)
// c:  offset 8  (align 4)
// a:  offset 12 (align 1)
// d:  offset 13 (align 1)
// 2 bytes padding
// sizeof(XGood) = 16