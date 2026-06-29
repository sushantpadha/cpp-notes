#include <iostream>
#include <bit>
#include <cassert>
#include <condition_variable>
#include <mutex>
#include <vector>

template <typename T>
class SimpleMPMC {
private:
    std::vector<T> data;

    // do these have to be atomic? no
    size_t write_idx = 0;
    size_t read_idx = 0;
    size_t count = 0;
    const size_t capacity = 0;

    std::mutex mtx;
    std::condition_variable not_full;
    std::condition_variable not_empty;

public:
    explicit SimpleMPMC(size_t n = 2) : capacity(n) {
        assert(n > 0);
        data.resize(capacity);
    }

    SimpleMPMC(const SimpleMPMC&) = delete;
    SimpleMPMC(SimpleMPMC&&) = delete;
    SimpleMPMC& operator=(const SimpleMPMC&) = delete;
    SimpleMPMC& operator=(SimpleMPMC&&) = delete;

    bool empty() const { std::lock_guard lock(mtx); return count == 0; }
    bool full() const { std::lock_guard lock(mtx); return count == capacity; }
    size_t size() const { std::lock_guard lock(mtx); return count; }

    void push(T item) {
        std::unique_lock lock(mtx);

        not_full.wait(lock, [&] { return count < capacity; });

        data[write_idx] = std::move(item);
        write_idx = (write_idx + 1) % capacity;
        count++;
        lock.unlock();

        not_empty.notify_one();
    }

    bool try_push(T item) {
        std::unique_lock lock(mtx);
        if (count == capacity) return false;
        
        data[write_idx] = std::move(item);
        write_idx = (write_idx + 1) % capacity;
        count++;
        lock.unlock();

        not_empty.notify_one();
        return true;
    }

    T pop() {
        std::unique_lock lock(mtx);

        not_empty.wait(lock, [&] { return count > 0; });

        T item = std::move(data[read_idx]);

        read_idx = (read_idx + 1) % capacity;
        count--;
        lock.unlock();
        
        not_full.notify_one();
        return item;
    }

    bool try_pop(T& item) {
        std::unique_lock lock(mtx);
        if (count == 0) return false;
        
        item = std::move(data[read_idx]);
        
        read_idx = (read_idx + 1) % capacity;
        count--;
        lock.unlock();

        not_full.notify_one();
        return true;
    }
};

template <typename T> class CockyMPMC
{
  private:
    template <typename S> struct alignas(S) Slot
    {
        std::byte data[sizeof(S)];
    };

    using SlotT = Slot<T>;
    static constexpr int CacheLineSize = 64;

    std::vector<SlotT> data;

    alignas(CacheLineSize) size_t write_idx{};
    alignas(CacheLineSize) size_t read_idx{};
    alignas(CacheLineSize) const size_t capacity{};
                           const size_t mask;

    mutable std::mutex mtx;
    std::condition_variable not_full;
    std::condition_variable not_empty;

    inline void advance(size_t &i) noexcept
    {
        // i = ((i + 1) & (mask)); // ! in new cuonting, no count needed but indices unbounded!
        ++i;
    }

    T &ref_at(size_t i)
    {
        // ! is launder necessary? do we over own aliased pointers?
        // ! no, but, compiler might assume old data at same slot!
        return *std::launder(reinterpret_cast<T*>(data[i & mask].data));
    }

    void destroy_at(size_t i)
    {
        std::destroy_at(reinterpret_cast<T*>(data[i & mask].data));
    }

    template <typename... Args> T *construct_at(size_t i, Args &&...args)
    {
        return std::construct_at(
            std::launder(reinterpret_cast<T *>(data[i & mask].data)), std::forward<Args...>(args...)
        );
    }

  public:
    explicit CockyMPMC(size_t n = 2) : capacity(n), mask(n - 1)
    {
        assert((n > 0) && ((n & (n - 1)) == 0));
        // allocate storage only
        data.resize(capacity);
    }

    ~CockyMPMC()
    {
        std::lock_guard lock(mtx); // ! main.cpp poorly written, so i need this, very very sad
        while (read_idx != write_idx)
        {
            destroy_at(read_idx);
            advance(read_idx);
        }
    }

    CockyMPMC(const CockyMPMC &) = delete;
    CockyMPMC(CockyMPMC &&) = delete;
    CockyMPMC &operator=(const CockyMPMC &) = delete;
    CockyMPMC &operator=(CockyMPMC &&) = delete;

    inline bool empty() const
    {
        std::lock_guard lock(mtx);
        return write_idx == read_idx;
    }
    inline bool full() const
    {
        std::lock_guard lock(mtx);
        return (write_idx - read_idx) == capacity;
    }

    void push(T item)
    {
        std::unique_lock lock(mtx);

        not_full.wait(lock, [&] { return (write_idx - read_idx) < capacity; });

        // placement new is old style!
        // new (&data[write_idx]) T(std::move(item));
        construct_at(write_idx, std::move(item));
        write_idx++;
        lock.unlock();

        not_empty.notify_one();
    }

    T pop()
    {
        std::unique_lock lock(mtx);

        not_empty.wait(lock, [&] { return (write_idx - read_idx) > 0; });

        auto item = std::move(ref_at(read_idx));
        destroy_at(read_idx);
        read_idx++;
        lock.unlock();

        not_full.notify_one();
        return item;
    }

    bool try_pop(T &item)
    {
        std::unique_lock lock(mtx);
        if ((write_idx - read_idx) == 0)
            return false;

        item = std::move(ref_at(read_idx));
        destroy_at(read_idx);
        read_idx++;
        lock.unlock();

        not_full.notify_one();
        return true;
    }
};