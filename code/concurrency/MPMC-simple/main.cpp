#include <atomic>
#include <cassert>
#include <chrono>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#include "q1.hpp"

// ! uniq ptr tests
template <template <typename> typename Queue> void unique_ptr_fifo_test()
{
    std::cout << "\n=== unique_ptr fifo ===\n";

    Queue<std::unique_ptr<int>> q(4);

    q.push(std::make_unique<int>(10));
    q.push(std::make_unique<int>(20));
    q.push(std::make_unique<int>(30));

    auto a = q.pop();
    auto b = q.pop();

    assert(*a == 10);
    assert(*b == 20);

    q.push(std::make_unique<int>(40));
    q.push(std::make_unique<int>(50));

    auto c = q.pop();
    auto d = q.pop();
    auto e = q.pop();

    assert(*c == 30);
    assert(*d == 40);
    assert(*e == 50);

    std::cout << "[PASS] unique_ptr fifo\n";
}

template <template <typename> typename Queue> void unique_ptr_mpmc_test()
{
    constexpr int P = 4;
    constexpr int C = 4;
    constexpr int N = 5000;

    Queue<std::unique_ptr<int>> q(128);

    std::atomic<int> consumed = 0;
    std::vector<int> results;
    std::mutex result_mtx;
    std::vector<std::thread> threads;
    threads.reserve(P + C);

    for (int p = 0; p < P; ++p)
    {
        threads.emplace_back([&, p]() {
            for (int i = 0; i < N; ++i)
            {
                q.push(std::make_unique<int>(p * N + i));
            }
        });
    }

    for (int c = 0; c < C; ++c)
    {
        threads.emplace_back([&]() {
            while (consumed.load(std::memory_order_relaxed) < P * N)
            {
                std::unique_ptr<int> x;
                if (q.try_pop(x))
                {
                    if (consumed.fetch_add(1, std::memory_order_relaxed) < P * N)
                    {
                        std::scoped_lock lock(result_mtx);
                        results.push_back(*x);
                    }
                }
            }
        });
    }

    for (auto &t : threads)
        t.join();

    assert(results.size() == P * N);

    std::unordered_map<int, int> freq;
    for (auto x : results)
        freq[x]++;

    for (int i = 0; i < P * N; ++i)
        assert(freq[i] == 1);

    std::cout << "[PASS] unique_ptr mpmc\n";
}

// ! string tests

template <template <typename> typename Queue> void string_fifo_test()
{
    std::cout << "\n=== string fifo ===\n";

    Queue<std::string> q(4);

    q.push("hello");
    q.push(std::string(1000, 'x'));
    q.push("world");

    assert(q.pop() == "hello");
    assert(q.pop() == std::string(1000, 'x'));

    q.push("again");
    q.push(std::string(2048, 'y'));

    assert(q.pop() == "world");
    assert(q.pop() == "again");
    assert(q.pop() == std::string(2048, 'y'));

    std::cout << "[PASS] string fifo\n";
}

template <template <typename> typename Queue> void string_mpmc_test()
{
    constexpr int P = 4;
    constexpr int C = 4;
    constexpr int N = 5000;

    Queue<std::string> q(128);

    std::atomic<int> consumed = 0;
    std::vector<std::string> results;
    std::mutex result_mtx;
    std::vector<std::thread> threads;
    threads.reserve(P + C);

    for (int p = 0; p < P; ++p)
    {
        threads.emplace_back([&, p]() {
            for (int i = 0; i < N; ++i)
            {
                q.push("P" + std::to_string(p) + ":" + std::to_string(i));
            }
        });
    }

    for (int c = 0; c < C; ++c)
    {
        threads.emplace_back([&]() {
            while (consumed.load(std::memory_order_relaxed) < P * N)
            {
                std::string x;
                if (q.try_pop(x))
                {
                    if (consumed.fetch_add(1, std::memory_order_relaxed) < P * N)
                    {
                        std::scoped_lock lock(result_mtx);
                        results.push_back(std::move(x));
                    }
                }
            }
        });
    }

    for (auto &t : threads)
        t.join();

    assert(results.size() == P * N);

    std::unordered_map<std::string, int> freq;
    for (auto &s : results)
        freq[s]++;

    for (int p = 0; p < P; ++p)
        for (int i = 0; i < N; ++i)
            assert(freq["P" + std::to_string(p) + ":" + std::to_string(i)] == 1);

    std::cout << "[PASS] string mpmc\n";
}

template <typename Queue> void single_thread_fifo_test()
{
    std::cout << "\n=== single-thread fifo ===\n";

    Queue q(4);

    q.push(1);
    q.push(2);
    q.push(3);

    assert(q.pop() == 1);
    assert(q.pop() == 2);

    q.push(4);
    q.push(5);

    assert(q.pop() == 3);
    assert(q.pop() == 4);
    assert(q.pop() == 5);

    std::cout << "[PASS] fifo ordering\n";
}

template <typename Queue> void wraparound_test()
{
    std::cout << "\n=== wraparound ===\n";

    Queue q(2);

    for (int i = 0; i < 10000; ++i)
    {
        q.push(i);
        assert(q.pop() == i);
    }

    std::cout << "[PASS] wraparound integrity\n";
}

template <typename Queue> void mpmc_correctness_test()
{
    constexpr int P = 4;
    constexpr int C = 4;
    constexpr int N = 1'000;

    Queue q(128);

    std::atomic<int> produced = 0;
    std::atomic<int> consumed = 0;

    std::vector<int> results;
    std::mutex result_mtx;

    std::vector<std::thread> threads;
    threads.reserve(P + C);

    for (int p = 0; p < P; ++p)
    {
        threads.emplace_back([&, p]() {
            for (int i = 0; i < N; ++i)
            {
                int val = p * N + i;
                q.push(val);
                produced.fetch_add(1, std::memory_order_relaxed);
            }
        });
    }

    for (int c = 0; c < C; ++c)
    {
        threads.emplace_back([&]() {
            while (consumed.load(std::memory_order_relaxed) < P * N)
            {
                int x;
                if (q.try_pop(x))
                {
                    if (consumed.fetch_add(1, std::memory_order_relaxed) < P * N) {
                        std::scoped_lock lock(result_mtx);
                        results.push_back(x);
                    }
                }
            }
        });
    }

    for (auto &t : threads)
        t.join();

    std::cout << "\n=== mpmc correctness ===\n";
    std::cout << "produced = " << produced << "\n";
    std::cout << "consumed = " << results.size() << "\n";

    assert(results.size() == P * N);

    std::unordered_map<int, int> freq;
    for (auto x : results)
        freq[x]++;

    for (int i = 0; i < P * N; ++i)
        assert(freq[i] == 1);

    std::cout << "[PASS] no loss / no dupes\n";
}

template <typename Queue> void burst_contention_test()
{
    constexpr int P = 8;
    constexpr int C = 8;
    constexpr int ROUNDS = 10000;
    constexpr int BURST = 16;

    Queue q(64);

    std::atomic<int> total{0};
    std::vector<std::thread> threads;
    threads.reserve(P + C);

    for (int p = 0; p < P; ++p)
    {
        threads.emplace_back([&]() {
            for (int r = 0; r < ROUNDS; ++r)
                for (int i = 0; i < BURST; ++i)
                    q.push(1);
        });
    }

    for (int c = 0; c < C; ++c)
    {
        threads.emplace_back([&]() {
            for (int r = 0; r < ROUNDS; ++r)
                for (int i = 0; i < BURST; ++i)
                    total += q.pop();
        });
    }

    for (auto &t : threads)
        t.join();

    assert(total == P * ROUNDS * BURST);
    std::cout << "[PASS] burst contention\n";
}

template <typename Queue> void perf_test()
{
    constexpr int P = 4;
    constexpr int C = 4;
    constexpr int OPS = 2'000'000;

    Queue q(4096);

    auto start = std::chrono::steady_clock::now();

    std::vector<std::thread> threads;
    threads.reserve(P + C);

    for (int p = 0; p < P; ++p)
        threads.emplace_back([&]() {
            for (int i = 0; i < OPS; ++i)
                q.push(i);
        });

    for (int c = 0; c < C; ++c)
        threads.emplace_back([&]() {
            for (int i = 0; i < OPS; ++i)
                (void)q.pop();
        });

    for (auto &t : threads)
        t.join();

    auto end = std::chrono::steady_clock::now();
    auto ns = static_cast<double>(std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count());

    std::cout << "\n=== perf (balanced) ===\n";
    std::cout << "throughput = " << (double)(P + C) * OPS * 1e9 / ns << " ops/sec\n";
}

template <typename Queue> void perf_heavy_contention()
{
    constexpr int P = 8;
    constexpr int C = 8;
    constexpr int OPS = 1'000'000;

    Queue q(64);

    auto start = std::chrono::steady_clock::now();

    std::vector<std::thread> threads;
    threads.reserve(P + C);

    for (int p = 0; p < P; ++p)
        threads.emplace_back([&]() {
            for (int i = 0; i < OPS; ++i)
                q.push(i);
        });

    for (int c = 0; c < C; ++c)
        threads.emplace_back([&]() {
            for (int i = 0; i < OPS; ++i)
                (void)q.pop();
        });

    for (auto &t : threads)
        t.join();

    auto end = std::chrono::steady_clock::now();
    auto ns = static_cast<double>(std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count());

    std::cout << "\n=== perf (heavy contention) ===\n";
    std::cout << "throughput = " << (double)(P + C) * OPS * 1e9 / ns << " ops/sec\n";
}

template <typename T> using Q = CockyMPMC<T>;

int main()
{
    using Qint = Q<int>;

    single_thread_fifo_test<Qint>();
    wraparound_test<Qint>();
    mpmc_correctness_test<Qint>();
    burst_contention_test<Qint>();

    string_fifo_test<Q>();
    string_mpmc_test<Q>();

    unique_ptr_fifo_test<Q>();
    unique_ptr_mpmc_test<Q>();

    perf_test<Qint>();
    perf_heavy_contention<Qint>();
}