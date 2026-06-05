#include <cstdint>
#include <cassert>
#include <optional>
#include <thread>
#include <chrono>
#include <print>

// Single producer, single consumer ring buffer
// 0. naive implementation, where we maintain [write + 1 < read] (modulo cap) so cap=N+1
// 1. simple locks
// 2. std::atomic on read and write idx
// 3. set release and acquire ordering on all accesses
// 4. mark self accesses as relaxed
// 5. disable false sharing            <---- HERE
// 6. cache the read_idx on write_idx's line and vice versa
// 7. set cap=N, remove modulo: change write condition to (write_idx - read_idx < N); idxs wrap around perfectly fine
// 8. DO NOT use fetch_add on atomic AND std::move the value - fetch_add has stronger cache coherence guarantees -> slower

template<typename T, std::size_t N>
class RingBuffer {
public:
    using value_t = T;
    using index_t = std::size_t;

    RingBuffer() {
        write_idx_.store(0, std::memory_order_relaxed);
        read_idx_.store(0, std::memory_order_relaxed);
    }

    RingBuffer(const RingBuffer&) = delete;
    RingBuffer(RingBuffer&&) = delete;
    RingBuffer& operator=(const RingBuffer&) = delete;
    RingBuffer& operator=(RingBuffer&&) = delete;

    bool try_push(const T& item) {
        auto write_idx = write_idx_.load(std::memory_order_relaxed);
        auto next_write_idx = advance(write_idx);
        if (next_write_idx == read_idx_.load(std::memory_order_acquire)) return false;
        buffer_[write_idx] = item;
        write_idx_.store(next_write_idx, std::memory_order_release);
        return true;
    }

    std::optional<T> try_pop() {
        auto read_idx = read_idx_.load(std::memory_order_relaxed);
        if (read_idx == write_idx_.load(std::memory_order_acquire)) return std::nullopt;
        auto item = buffer_[read_idx];
        read_idx_.store(advance(read_idx), std::memory_order_release);
        return item;
    }

private:
    static constexpr index_t capacity = N+1;
    std::array<value_t, capacity> buffer_{};

    alignas(64) std::atomic<index_t> write_idx_{};
    alignas(64) std::atomic<index_t> read_idx_{};

    inline index_t advance(index_t i) const { return (i + 1) % capacity; }
};

int main() {
    static constexpr std::size_t N = 256;

    auto ring_buffer = RingBuffer<int, N>{};

    for (std::size_t i{}; i < N; ++i) {
        assert(ring_buffer.try_push(i));
    }

    assert(false == ring_buffer.try_push(0));

    for (std::size_t i{}; i < N; ++i) {
        assert(*ring_buffer.try_pop() == i);
    }

    assert(ring_buffer.try_pop() == std::nullopt);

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

        while (popped < SAMPLE) {
            if (auto val = ring_buffer.try_pop()) {
                checksum ^= *val;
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