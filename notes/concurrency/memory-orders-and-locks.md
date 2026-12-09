# Memory orders and locks

See also [atomics and false sharing](atomics-and-false-sharing.md), [`code/concurrency/`](../../code/concurrency), [`code/memory/spin-mutex-RA.cpp`](../../code/memory/spin-mutex-RA.cpp), and [Dave Kilian on acquire/release](https://davekilian.com/acquire-release.html).

## ARM memory model

ARM is **weakly ordered**. The hardware makes almost no ordering promises by default. Any reordering that doesn't violate single-thread correctness is fair game - store-store, load-load, load-store, store-load can all be reordered. Contrast with x86 (TSO) which only allows store-load reordering.

ARM has explicit barrier instructions:
- `dmb ish` - full data memory barrier, all accesses ordered
- `stlr` - store-release
- `ldar` - load-acquire
- `ldxr`/`stxr` - load-exclusive/store-exclusive pair for atomics (the LL/SC mechanism ARM uses instead of x86's CAS)

consequence: on ARM, every C++ memory order above relaxed actually costs real instructions. on x86 most are free because TSO already provides them. this is why you can't reason about C++ memory order cost without knowing the target ISA.

---

## Memory orders: typical uses

**relaxed**

```cpp
// shared_ptr refcount increment
// you only care the count is atomically incremented
// you don't need to synchronize any other data
ref_count.fetch_add(1, std::memory_order_relaxed);

// metrics / stats counter
// no data depends on this value being seen in order
request_count.fetch_add(1, std::memory_order_relaxed);

// per-thread ID assignment
static std::atomic<int> next_id{0};
int my_id = next_id.fetch_add(1, std::memory_order_relaxed);
```

reasoning: you have a counter. no other memory operations need to be visible before/after it. atomicity is all you need. using seq_cst here is wasteful - pays for a full barrier you don't need.

---

**release / acquire**

```cpp
// the canonical producer-consumer
std::atomic<bool> data_ready{false};
int payload = 0;

// producer thread
payload = 42;
data_ready.store(true, std::memory_order_release);
// everything above the release is visible to whoever acquires

// consumer thread
while (!data_ready.load(std::memory_order_acquire));
assert(payload == 42);  // guaranteed
// everything after the acquire sees what producer wrote before release
```

```cpp
// publish a pointer to initialized data
std::atomic<Node*> published{nullptr};

// writer
Node* n = new Node();
n->val = 100;           // must be visible before ptr is published
published.store(n, std::memory_order_release);

// reader
Node* p = published.load(std::memory_order_acquire);
if (p) use(p->val);     // safe - acquire ensures n->val=100 is visible
```

reasoning: you have data + a flag/pointer. release says "I'm done writing, here's the signal." acquire says "I saw the signal, give me the data." the synchronizes-with relationship is established only when the acquire reads the value written by the release - not before.

---

**acq_rel**

```cpp
// mutex lock and unlock
std::atomic<bool> lock{false};

void acquire_lock() {
    while (lock.exchange(true, std::memory_order_acquire));
    // acquire: nothing after this floats above
}
void release_lock() {
    lock.store(false, std::memory_order_release);
    // release: nothing before this sinks below
}

// shared_ptr refcount decrement - must be acq_rel
// release: ensures all accesses to the object happen before decrement
// acquire: ensures when count hits 0, destructor sees all writes
ref_count.fetch_sub(1, std::memory_order_acq_rel);
// if result == 0: call destructor
```

reasoning: for read-modify-write operations that sit in the middle of a synchronization chain. the load part needs acquire (see prior writes), the store part needs release (publish this change). `acq_rel` gives both. pure stores use release, pure loads use acquire, RMW in the middle uses acq_rel.

---

**seq_cst**

```cpp
// default - use when unsure or when global ordering across multiple atomics matters
std::atomic<int> x{0}, y{0};

// thread 1          // thread 2
x.store(1);          y.store(1);          // seq_cst by default
int ry = y.load();   int rx = x.load();
// guaranteed: NOT (ry==0 && rx==0)
// seq_cst gives a single total order all threads agree on

// use for: flags that multiple threads both read and write
// use for: any time you're unsure - it's always correct, just costs more
std::atomic<bool> flag{false};  // default seq_cst - simplest correct choice
```

reasoning: if you have multiple atomics and multiple threads and you need all threads to agree on the order things happened - seq_cst. release/acquire only synchronizes pairs of threads through a specific atomic. seq_cst is a global total order.

---

## Synchronization primitives

**mutex**

```cpp
#include <mutex>
std::mutex mu;

mu.lock();           // blocks until acquired
mu.unlock();

std::lock_guard<std::mutex> lg(mu);    // RAII lock - releases on scope exit
std::unique_lock<std::mutex> ul(mu);   // RAII but movable, can unlock early
ul.unlock();         // can manually unlock
ul.lock();           // and relock - needed for condition variables

// try_lock - non-blocking
if (mu.try_lock()) {
    // got it
    mu.unlock();
}
```

internally: on Linux, `pthread_mutex_t`, which uses a futex. fast path is a single atomic CAS in userspace - no syscall. slow path (contended) calls `futex_wait` - syscall that blocks the thread. unlock: atomic store, if waiters exist call `futex_wake`.

---

**spinlock - busy wait, no syscall**

```cpp
struct Spinlock {
    std::atomic<bool> flag{false};

    void lock() {
        while (flag.exchange(true, std::memory_order_acquire))
            while (flag.load(std::memory_order_relaxed));  // inner: just read, no RMW
            // relaxed inner loop: avoid hammering the cache bus with exchange
    }
    void unlock() {
        flag.store(false, std::memory_order_release);
    }
};
```

use when: critical section is very short (nanoseconds), contention is rare, and you cannot afford the syscall overhead of a mutex sleep/wake. HFT hot path. never use in user-facing code - wastes CPU if lock is held long.

inner relaxed loop pattern: `exchange` is an RMW - causes cache line invalidation on every iteration. reading with a plain `load` first avoids the bus traffic until the flag actually changes. called "test and test-and-set" (TTAS).

---

**recursive_mutex**

```cpp
std::recursive_mutex rmu;
rmu.lock();   // thread can lock again without deadlocking
rmu.lock();   // ok - same thread, count incremented
rmu.unlock();
rmu.unlock(); // must unlock same number of times
```

use when: a function that holds a lock calls another function that also tries to acquire the same lock. generally a design smell - usually means you should refactor. costs more than plain mutex.

---

**shared_mutex - readers-writer lock**

```cpp
#include <shared_mutex>
std::shared_mutex rw;

// multiple readers simultaneously
std::shared_lock<std::shared_mutex> read_lock(rw);   // shared - concurrent reads ok

// exclusive writer
std::unique_lock<std::shared_mutex> write_lock(rw);  // exclusive - blocks all readers
```

use when: reads are frequent, writes are rare. read-heavy caches, config, routing tables. on x86 shared_lock has overhead even with no contention - don't use for write-heavy workloads, plain mutex is faster there.

---

**condition variable**

```cpp
std::mutex mu;
std::condition_variable cv;
bool ready = false;

// waiter thread
std::unique_lock<std::mutex> ul(mu);
cv.wait(ul, []{ return ready; });   // atomically: unlock mu, sleep, relock on wake
// after wait: mu is held, ready == true

// notifier thread
{
    std::lock_guard<std::mutex> lg(mu);
    ready = true;
}
cv.notify_one();   // wake one waiter
cv.notify_all();   // wake all waiters
```

**spurious wakeups**: `cv.wait` can wake up with no notification. always use the predicate overload - it re-checks and goes back to sleep if predicate is false. never use `wait` without predicate.

**missed wakeups**: notifier sets `ready=true` and calls `notify_one` before waiter calls `wait`. without the predicate check, waiter sleeps forever. predicate overload handles this - checks condition before sleeping.

internally: `futex_wait` / `futex_wake` on Linux. the mutex must be held when calling `wait` - cv atomically releases it and puts the thread to sleep, preventing the race between checking the condition and sleeping.

---

**semaphore (C++20)**

```cpp
#include <semaphore>
std::counting_semaphore<10> sem{3};  // max 10, initial count 3
std::binary_semaphore bin_sem{1};    // max 1 - equivalent to mutex but no ownership

sem.acquire();    // decrement count, block if 0
sem.release();    // increment count, wake a waiter
sem.try_acquire(); // non-blocking
```

difference from mutex: semaphore has no ownership - one thread can `release` what another thread `acquire`d. useful for: producer-consumer slot counting, limiting concurrency to N threads, signaling between threads.

---

**atomic_flag - the minimal primitive**

```cpp
std::atomic_flag flag = ATOMIC_FLAG_INIT;  // guaranteed lock-free

flag.test_and_set(std::memory_order_acquire);  // returns old value, sets to true
flag.clear(std::memory_order_release);          // sets to false
flag.test(std::memory_order_relaxed);           // C++20 - read without setting
```

`atomic_flag` is the only type the standard guarantees is lock-free (C++20 adds `atomic_signed_lock_free` / `atomic_unsigned_lock_free` aliases). everything else (`atomic<int>` etc) is usually lock-free on modern hardware but technically implementation-defined. use `atomic_flag` to build a minimal spinlock with zero overhead.

---

## Cost summary

Ballpark numbers for x86, uncontended; measure on your machine.

| primitive | uncontended cost | contended cost | syscall? |
|---|---|---|---|
| spinlock | ~5ns (CAS) | burns CPU | no |
| mutex | ~25ns (futex fast path) | blocks thread | only contended |
| recursive_mutex | ~30ns | blocks | only contended |
| shared_mutex read | ~30ns | blocks writers | only contended |
| condition variable wait | - | blocks | yes |
| semaphore | ~25ns | blocks | only contended |

on x86 specifically: relaxed ≈ acquire ≈ release loads and stores are plain `mov`s (only compiler barriers). a seq_cst **store** is `xchg` (or `mov` + `mfence`), ~20-100 cycles: the one that actually costs. any RMW (`fetch_add`, `exchange`, CAS) is `lock`-prefixed and a full barrier on x86 whatever order you ask for.
