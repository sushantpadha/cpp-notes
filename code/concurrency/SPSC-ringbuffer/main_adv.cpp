#include <cstdint>
#include <cassert>
#include <optional>
#include <thread>
#include <chrono>
#include <print>
#include <new>

// Single producer, single consumer ring buffer
// 0. naive implementation, where we maintain [write + 1 < read] (modulo cap) so cap=N+1
// 1. simple locks
// 2. std::atomic on read and write idx
// 3. set release and acquire ordering on all accesses
// 4. mark self accesses as relaxed
// 5. disable false sharing
// 6. cache the read_idx on write_idx's line and vice versa
// 7. set cap=N, assume power of 2, remove modulo:
//      change write condition to (write_idx - read_idx < N); idxs wrap around perfectly fine
// 8. DO NOT use fetch_add on atomic AND std::move the value - fetch_add has stronger cache coherence guarantees -> slower
// 9. Decision: allocate raw memory instead of default constructing -> faster init but slower in hot loop
//      Only do if data not trivially constructible
// 10. Ensure the aligment is as intended by packing into structs
// 11. Reduce std::optional overhead by passing reference
// <--- HERE

template<typename T, std::size_t N>
class RingBuffer {
public:
    using value_t = T;
    using index_t = std::size_t;
    // ! weird? feature macro is defined but this member is not defined; probably coz i hard installed g++16
    // static constexpr std::size_t cache_line = std::hardware_destructive_interference_size;
    static constexpr std::size_t cache_line = 64uz;

    static_assert((N > 0) && ((N & (N - 1)) == 0), "capacity must be power of 2");

    RingBuffer() = default;

    RingBuffer(const RingBuffer&) = delete;
    RingBuffer(RingBuffer&&) = delete;
    RingBuffer& operator=(const RingBuffer&) = delete;
    RingBuffer& operator=(RingBuffer&&) = delete;

    bool try_push(const T& item) {
        auto write = producer.write.load(std::memory_order_relaxed); // self access so relaxed
        if (write - producer.cache_read == N) {
            producer.cache_read = consumer.read.load(std::memory_order_acquire); // update with acquire to synchronize
            // cache_read <= live_read so this is a good way to check
            if (write - producer.cache_read == N) return false;
        }
        buffer_[write & MASK] = item;
        producer.write.store(write + 1, std::memory_order_release); // need release guarantee here
        return true;
    }

    bool try_pop(T& item) {
        auto read = consumer.read.load(std::memory_order_relaxed);
        if (read == consumer.cache_write) {
            consumer.cache_write = producer.write.load(std::memory_order_acquire);
            if (read == consumer.cache_write) return false;
        }
        item = std::move(buffer_[read & MASK]);
        consumer.read.store(read + 1, std::memory_order_release);
        return true;
    }

private:
    //  ! default initializing here
    // this is good for small types where def ctor is cheap, and reconstructing/deleting is expensive
    std::array<value_t, N> buffer_{};
    static constexpr index_t MASK = N-1;

    struct alignas(cache_line) producer_t {
        std::atomic<index_t> write{};
        index_t cache_read{};
    } producer;

    struct alignas(cache_line) consumer_t {
        std::atomic<index_t> read{};
        index_t cache_write{};
    } consumer;
};

int main() {
    static constexpr std::size_t N = 256;

    auto ring_buffer = RingBuffer<int, N>{};

    for (std::size_t i{}; i < N; ++i) {
        assert(ring_buffer.try_push(i));
    }

    assert(false == ring_buffer.try_push(0));

    for (std::size_t i{}; i < N; ++i) {
        int val{};
        assert(ring_buffer.try_pop(val));
        assert(val == i);
    }

    {
        int val{};
        assert(false == ring_buffer.try_pop(val));
    }

    constexpr int SAMPLE = 10'000'000;

    auto t0 = std::chrono::steady_clock::now();

    std::thread producer([&] {
        for (int i = 0; i < SAMPLE; i++) {
            while (!ring_buffer.try_push(i));
        }
    });

    uint64_t checksum = 0;

    std::thread consumer([&] {
        int popped = 0;
        int val{};

        while (popped < SAMPLE) {
            if (ring_buffer.try_pop(val)) {
                checksum ^= val;
                popped++;
            }
        }
    });

    producer.join();
    consumer.join();

    auto t1 = std::chrono::steady_clock::now();

    double ms = std::chrono::duration_cast<
        std::chrono::microseconds
    >(t1 - t0).count() / 1000.0;

    auto throughput = SAMPLE / ms / 1000.0;

    std::println(
        "{} M ops/sec | checksum: {}",
        throughput,
        checksum
    );
}