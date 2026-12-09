# [cppcon] Atomics and false sharing

- Talk: https://www.youtube.com/watch?v=ZQFzMfHIxng
- [cppreference: hardware_destructive_interference_size](https://en.cppreference.com/w/cpp/thread/hardware_destructive_interference_size.html)
- See also [memory orders and locks](memory-orders-and-locks.md); MESI itself is in the systems notes (`notes/systems/notes/concurrency/mesi-cache-coherence.md`).

- `hardware_constructive_interference_size`: Maximum contiguous memory size promoting true sharing by fitting within a single L1 cache line.
- `hardware_destructive_interference_size`: Minimum byte offset between concurrent objects required to prevent false sharing. Maps to physical cache line dimensions (typically 64 or 128 bytes).
- `alignas`: Overrides default compiler structure packing. Forces specific byte boundary alignment to explicitly dictate physical cache line mapping.
- `std::memory_order_relaxed`: The operation is still atomic but orders nothing around it: no synchronization with other threads, and the compiler and CPU may reorder surrounding accesses. On x86 an RMW is `lock xadd` either way (a `lock` prefix is already a full barrier); relaxed only saves the `mfence`/`xchg` on stores and lets the compiler reorder. On ARM it drops the `ldar`/`stlr`/`dmb`.
- MESI Protocol: Hardware cache coherency state machine. Operates strictly at the cache line granularity, ignoring logical variable boundaries.
- False Sharing: Performance degradation occurring when logically independent variables reside on the same physical cache line. Modification by one core forces hardware invalidation of the entire cache line for all other cores. Induces cache line bouncing: mandatory L1 misses, forced flushes to shared L3, and continuous interconnect fetch cycles.

Fix for false sharing: give each hot, independently written variable its own cache line.

```cpp
struct alignas(std::hardware_destructive_interference_size) PaddedCounter {
    std::atomic<std::uint64_t> value{0};
};
PaddedCounter per_thread[N];   // each counter on its own line
```
