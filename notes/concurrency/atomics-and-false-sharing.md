# [cppcon] atomics

refer https://www.youtube.com/watch?v=ZQFzMfHIxng

we discuss some points about memory and caches here: https://en.cppreference.com/w/cpp/thread/hardware_destructive_interference_size.html

- hardware_constructive_interference_size: Maximum contiguous memory size promoting true sharing by fitting within a single L1 cache line.
- hardware_destructive_interference_size: Minimum byte offset between concurrent objects required to prevent false sharing. Maps to physical cache line dimensions (typically 64 or 128 bytes).
- alignas: Overrides default compiler structure packing. Forces specific byte boundary alignment to explicitly dictate physical cache line mapping.
- std::memory_order_relaxed: Executes indivisible hardware atomic instructions (e.g., LOCK XADD) while suppressing global memory barriers (e.g., MFENCE). Eliminates cross-thread synchronization and instruction ordering guarantees for surrounding memory. (btw on x86 any RMW is `lock`-prefixed and the lock prefix is itself a full barrier, so relaxed `fetch_add` is the same `lock xadd`; relaxed only saves the `xchg`/`mfence` on seq_cst stores and lets the compiler reorder)
- MESI Protocol: Hardware cache coherency state machine. Operates strictly at the cache line granularity, ignoring logical variable boundaries.
- False Sharing: Performance degradation occurring when logically independent variables reside on the same physical cache line. Modification by one core forces hardware invalidation of the entire cache line for all other cores. Induces cache line bouncing: mandatory L1 misses, forced flushes to shared L3, and continuous interconnect fetch cycles.
