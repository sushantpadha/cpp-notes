# malloc, page faults and the kernel

Interview summary. See also [operator new](operator-new.md).

**The full stack, top to bottom:**

`new` calls `operator new` calls `malloc` - malloc is a userspace library (glibc's ptmalloc, or tcmalloc/jemalloc if you've swapped it). malloc never directly allocates memory from the kernel on every call. that would be absurdly slow. instead it manages a userspace heap - a big region it got from the kernel earlier, carved up and handed out in pieces.

---

**How malloc actually gets memory from the kernel - two syscalls:**

`brk()` - moves the "program break" (end of the heap segment) upward. cheap, contiguous, used for small allocations. the heap grows linearly in virtual address space.

`mmap(MAP_ANONYMOUS)` - maps a fresh page-aligned region of virtual address space. used for large allocations (typically >128KB in glibc). completely separate from the heap segment.

malloc calls these rarely - only when its internal free lists are exhausted. most `malloc` calls are purely userspace: find a free chunk in the free list, carve it up, return pointer. no syscall, no kernel involvement.

---

**Why malloc can trigger a page fault - the critical insight:**

`brk()` and `mmap()` give you virtual address space, not physical memory. the kernel is lazy - it records the region but does not fill in page table entries. no physical RAM assigned yet.

the moment you actually *write* to that memory for the first time - say, `memset` on a freshly malloc'd buffer - the CPU tries to access that virtual address, finds no physical page mapped, and raises a hardware exception: the page fault.

kernel's page fault handler fires, allocates a physical page, updates the page table, returns to userspace. your write completes. this is called a **demand page fault** - page is only physically backed on first access.

this is why in HFT you pre-fault your memory at startup:

```c
mlockall(MCL_CURRENT | MCL_FUTURE);  // lock and pre-fault all current and future pages
```

or just memset all your pre-allocated pools at init. forces all page faults to happen at startup, not during a trade. latency during startup = fine. latency during order submission = catastrophic.

---

**The malloc internals that can go wrong:**

**Fragmentation.** malloc maintains free lists - bins of different size classes. you alloc 100 objects of 32 bytes, free every other one. now you have 50 free 32-byte chunks scattered around. if you then ask for one 1600-byte chunk, malloc can't satisfy it even though technically 1600 bytes are free - they're not contiguous. it has to call `brk()`/`mmap()` for more. over time this fragments the heap badly.

**Lock contention.** glibc ptmalloc uses per-arena locks - a mutex per arena (group of heap regions). under multithreaded load, threads contend on these locks. tcmalloc/jemalloc solve this with per-thread caches - each thread has a local pool of small objects, no lock needed until the local cache is exhausted.

**False sharing.** two threads allocate small objects back to back. they end up on the same 64-byte cache line. thread A writes its object, thread B writes its object - cache line ping-pongs between CPU cores even though they're writing different addresses. this is a malloc-layout problem - allocator placed them too close. jemalloc is specifically designed to avoid this.

**Heap metadata corruption.** malloc stores its bookkeeping (chunk size, free/used bit, prev/next pointers in free list) in headers adjacent to your allocation. buffer overflow past the end of your allocation overwrites the next chunk's header. next time malloc tries to use that chunk - reads corrupt metadata, crashes or worse. ASan catches this by placing guard bytes (redzones) around allocations and checking them on access.

**Transparent huge pages (THP).** Linux can promote contiguous 4KB pages to 2MB huge pages automatically. good for throughput (fewer TLB misses). bad for latency - the promotion itself involves memory copying and can cause a multi-millisecond pause at random. HFT systems explicitly disable THP: `echo never > /sys/kernel/mm/transparent_hugepage/enabled`.

---

**The kernel side - virtual memory layout:**

every process has a virtual address space (48-bit on x86-64 = 256TB usable). divided into segments: text (code), data (globals), heap (grows up via brk), stack (grows down), mmap region (shared libs, anonymous mappings). malloc owns the heap segment + mmap region.

the page table maps virtual → physical. 4-level page table walk on x86-64: PGD (PML4) → PUD → PMD → PTE → physical page. TLB caches recent translations - TLB miss = full 4-level walk = ~100 cycles. this is why huge pages help: 2MB page = fewer TLB entries needed to cover same memory.

**OOM killer.** if physical memory exhausted, kernel's OOM killer picks a process (by `oom_score`: mostly resident memory, adjusted by `/proc/<pid>/oom_score_adj`) and sends SIGKILL. malloc returns non-null (virtual space allocated) but the write page-faults and the kernel has no physical page to give - OOM kill fires. this is why `malloc` returning non-null doesn't guarantee you can actually use the memory.

overcommit behavior controlled by `/proc/sys/vm/overcommit_memory`. set to 2 in some HFT environments - kernel will refuse allocations it can't actually back with physical memory. malloc returns nullptr instead of OOM killing later.

---

**Where it goes wrong in practice, summarized:**

page fault at unexpected time → latency spike → missed trade. fix: pre-fault at startup.

malloc lock contention under threads → latency spike. fix: tcmalloc/jemalloc.

heap fragmentation → unexpected `brk()`/`mmap()` call in hot path → syscall overhead + potential page fault. fix: pool allocator, no malloc in hot path at all.

THP promotion pause → random multi-ms stall. fix: disable THP.

OOM kill → process dead with no warning. fix: overcommit=2, monitor RSS.

buffer overflow corrupts heap metadata → crash or silent data corruption. fix: ASan in testing, pool allocators in prod (fixed-size chunks have no adjacent metadata to corrupt).
