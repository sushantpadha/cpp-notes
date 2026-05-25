// ===== LAYOUT =====
// typical 64-bit implementation (libc++ / libstdc++)
// sizeof(string) == 24 bytes always (3 pointers worth)

struct string {
    // SSO threshold: 15 chars + null on 64-bit (fits in 24 bytes)
    // two modes — discriminated by a flag bit

    // HEAP MODE (size > 15):
    char*  ptr;       // 8 bytes — heap buffer pointer
    size_t size;      // 8 bytes
    size_t capacity;  // 8 bytes — allocated size (not including null)
    // total: 24 bytes, actual data on heap

    // SSO MODE (size <= 15):
    char   buf[16];   // inline buffer — data lives HERE, no heap
    // size stored in remaining bits
    // total: 24 bytes, no heap alloc at all
};

// flag bit: typically the high bit of capacity (heap mode)
// or last byte of buf (SSO mode) — implementation defined
// libc++ and libstdc++ differ in exact layout

// ===== CONSTRUCTION =====
string s = "hi";
// strlen("hi") = 2 <= 15 — SSO
// copies "hi\0" into buf
// no malloc called

string s2 = "this exceeds fifteen chars easily";
// strlen > 15 — heap mode
// malloc(len + 1) for buffer
// copies chars in
// sets ptr, size, capacity

// ===== COPY CTOR =====
string t = s2;
// heap mode: malloc new buffer, memcpy chars
// SSO mode: just memcpy the 24-byte struct (no heap alloc)
// always a deep copy — t gets independent buffer

// ===== MOVE CTOR =====
string u = std::move(s2);
// heap mode: steal ptr, size, capacity. set s2.ptr = nullptr (or SSO empty)
// SSO mode: memcpy 24 bytes (no heap to steal — SSO is inline)
// SSO move is essentially same cost as SSO copy — no speedup
// heap move: O(1) — just pointer swap

// ===== GROWTH STRATEGY =====
string g;
g.reserve(1);    // capacity = 1 (or impl minimum)
g.push_back('a');
g.push_back('b'); // if size == capacity:
                  // new_cap = old_cap * 1.5 or 2 (impl defined, typically 2x)
                  // malloc(new_cap)
                  // memcpy old buffer
                  // free old buffer
                  // all ptrs/refs/iterators into old buffer NOW DANGLING

// ===== CAPACITY VS SIZE =====
string x = "hello";
// size     = 5  (chars stored)
// capacity = 15 (SSO — full inline buffer available)
// length of null terminator NOT counted in size
// c_str() always appends null — guaranteed by standard

x.reserve(100);
// capacity = 100 (at least), size = 5
// now heap mode even though size <= 15
// SSO abandoned once you explicitly reserve past threshold

// ===== SHRINK =====
x.clear();
// size = 0, capacity unchanged, heap buffer kept
// ptr still valid, buffer just has null at [0]

x.shrink_to_fit();
// hint — may free excess, may go back to SSO, may do nothing
// implementation defined — don't rely on it

// ===== NULL TERMINATOR =====
// standard guarantees s[s.size()] == '\0'
// c_str() and data() return same ptr since C++11
// modifying via data() ptr: UB before C++17, defined after
// s[s.size()] = 'x' — UB always

// ===== SMALL STRING NUMBERS =====
// libstdc++: SSO for <= 15 chars (stores size in last byte of buf)
// libc++:    SSO for <= 22 chars on some platforms
// MSVC:      SSO for <= 15 chars
// exact threshold: sizeof(string) - 1 - sizeof(size_t) roughly

// ===== MEMORY DIAGRAM — heap mode =====
// stack:  [ ptr=0xABCD | size=20 | cap=32 ]
// heap:   [ 'h','e','l','l','o',...,'\0'  ]

// ===== MEMORY DIAGRAM — SSO mode =====
// stack:  [ 'h','i','\0', x,x,x,x,x,x,x,x,x,x,x,x,x | size_and_flag ]
// heap:   (nothing)