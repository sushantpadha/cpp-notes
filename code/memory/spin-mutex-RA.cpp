#include <atomic>
#include <thread>
#include <iostream>

// ===== SPINLOCK =====

struct Spinlock {
    std::atomic<bool> flag{false};

    void lock() {
        // outer loop: try to atomically set flag true
        // exchange returns OLD value
        // if old value was false: we got the lock
        // if old value was true: someone else has it, keep trying
        while (flag.exchange(true, std::memory_order_acquire)) {
            // inner loop: just READ until flag looks free
            // avoids hammering cache bus with RMW (exchange) every iteration
            // relaxed: we don't care about ordering here, just polling
            while (flag.load(std::memory_order_relaxed))
                ;   // spin — burns CPU, no syscall, no sleep
        }
        // HERE: we atomically saw false and set true
        // acquire: everything AFTER this point sees what
        //          whoever last called unlock() wrote before their release
    }

    void unlock() {
        // plain store — no RMW needed, we OWN the flag right now
        // release: everything we wrote BEFORE this is visible
        //          to whoever next calls lock() and acquires
        flag.store(false, std::memory_order_release);
    }
};

// ===== MUTEX (simplified — shows the semantics, not futex internals) =====

#include <mutex>

// std::mutex semantics are equivalent to:
struct SimpleMutex {
    std::atomic<bool> flag{false};

    void lock() {
        while (true) {
            // try to grab it
            bool expected = false;
            if (flag.compare_exchange_weak(
                    expected,               // expected: must be false to succeed
                    true,                   // desired: set to true
                    std::memory_order_acquire,  // success order
                    std::memory_order_relaxed)) // failure order — just retrying
            {
                return;  // got the lock
            }
            // DIFFERENCE FROM SPINLOCK:
            // instead of burning CPU, yield to OS scheduler
            // real mutex calls futex_wait here — thread is descheduled
            std::this_thread::yield();   // simplified — real mutex sleeps harder
        }
    }

    void unlock() {
        flag.store(false, std::memory_order_release);
        // real mutex calls futex_wake here if any threads are waiting
    }
};

// ===== RAII WRAPPER — how lock_guard works =====

template<typename Lock>
struct LockGuard {
    Lock& lock_;

    explicit LockGuard(Lock& l) : lock_(l) {
        lock_.lock();    // acquire on construction
    }
    ~LockGuard() {
        lock_.unlock();  // release on destruction — guaranteed even if exception
    }

    LockGuard(const LockGuard&) = delete;
    LockGuard& operator=(const LockGuard&) = delete;
};

// ===== USAGE + SEMANTICS DEMO =====

Spinlock sl;
int shared_data = 0;

void writer(int val) {
    sl.lock();
    // CRITICAL SECTION:
    // acquire in lock() means: we see all writes
    // made before the previous unlock()'s release
    shared_data = val;   // safe — no other thread in here
    sl.unlock();
    // release in unlock() means: shared_data = val
    // is visible to whoever next acquires
}

// with RAII:
void writer_raii(int val) {
    LockGuard<Spinlock> guard(sl);  // lock() called here
    shared_data = val;
}   // ~LockGuard: unlock() called here — even if exception thrown

// ===== KEY SEMANTIC DIFFERENCES =====

// SPINLOCK:
// - lock() burns CPU in a loop until acquired (no sleep)
// - no syscall ever
// - thread stays scheduled — immediately runs when lock releases
// - latency: very low IF contention is rare and hold time is short
// - problem: if lock held for 1ms, waster spins for 1ms burning a core

// MUTEX (real std::mutex):
// - lock() tries once, if fails → futex_wait → thread descheduled by OS
// - thread wakes when unlock() calls futex_wake
// - no CPU wasted while waiting
// - problem: syscall overhead ~1-5μs, context switch ~10μs
//            even uncontended mutex ~25ns due to atomic + memory barrier

// WHEN TO USE WHICH:
// spinlock:  critical section < ~50ns, contention rare, real-time/HFT
// mutex:     critical section > ~1μs, or any user-facing code, or many waiters

int main() {
    std::thread t1(writer, 42);
    std::thread t2(writer, 99);
    t1.join();
    t2.join();
    std::cout << shared_data << "\n";  // 42 or 99, never torn
}