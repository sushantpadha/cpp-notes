#include<algorithm>
#include<cstdio>
#include<iostream>
#include<utility>
#include<type_traits>
#include<cstddef>
#include<memory>
#include<atomic>

template<typename D, typename T>
concept ValidDeleter = (!std::is_array_v<T> && std::is_invocable_v<D, T*>)
                || (std::is_array_v<T> && std::is_invocable_v<D, std::remove_extent_t<T>*>);

template<class T>
class shared_ptr {
    template <typename> friend class shared_ptr;

    class control_base {
        virtual void add_strong() noexcept = 0;
        virtual void add_weak() noexcept = 0;

        virtual void del_strong() noexcept = 0;
        virtual void del_weak() noexcept = 0;

        virtual ~control_base() = default;
    };

    template <class U, class Deleter = std::default_delete<U>>
    requires ValidDeleter<Deleter, U>
    class control_impl final : public control_base {
        using pointer = std::remove_extent_t<U>*;

        pointer base;
        [[no_unique_address]] Deleter deleter = Deleter();
        std::atomic<size_t> strong_refcnt = 1;
        std::atomic<size_t> weak_refcnt = 1;

        public:
        control_impl(pointer p, Deleter d = Deleter()) : base(p), deleter(d) {}

        void add_strong() noexcept final { strong_refcnt.fetch_add(1, std::memory_order_relaxed); }
        void add_weak() noexcept final { weak_refcnt.fetch_add(1, std::memory_order_relaxed); }

        void del_strong() noexcept final {
            // ! crazy optimization: update only needs to be release; acquire only if you're actually deleting
            if (strong_refcnt.fetch_sub(1, std::memory_order_release) == 1) {

                // ! acquire to pull all updates before deletion
                std::atomic_thread_fence(std::memory_order_acquire);

                deleter(base);
                del_weak();
            }
        }
        void del_weak() noexcept final {
            if (weak_refcnt.fetch_sub(1, std::memory_order_release) == 1) {
                std::atomic_thread_fence(std::memory_order_acquire);
                delete this;
            }
        }
    };

    using value_type = std::remove_extent_t<T>;
    using pointer = value_type*;
    static constexpr bool is_array = std::is_array_v<T>;

    pointer ptr = nullptr;
    control_base* control = nullptr;

    constexpr void _deleter() noexcept {
        if (control == nullptr) return;
        control->del_strong();
        ptr = nullptr;
        control = nullptr;
    }

    constexpr pointer _release() noexcept {
        return std::exchange(ptr, nullptr);
    }

public:
    constexpr shared_ptr() = default;
    template<typename Deleter = std::default_delete<T>>
    requires ValidDeleter<Deleter, T>
    constexpr explicit shared_ptr(pointer p, Deleter d = Deleter()) noexcept {
        try {
            control = new control_impl<T, Deleter>(p, d);
            ptr = p;
        } catch (...) {
            d(p);
            throw;
        }
    }

    constexpr ~shared_ptr() {
        _deleter();
    }

    template <typename U>
    requires std::is_constructible_v<std::remove_extent_t<U>*, pointer>
    constexpr shared_ptr(const shared_ptr<U>& s) {
        ptr = static_cast<pointer>(s.ptr);
        control = s.control;
        if (control) control->add_strong();
    }

    template <typename U>
    requires std::is_constructible_v<std::remove_extent_t<U>*, pointer>
    constexpr shared_ptr(shared_ptr<U>&& s) : ptr(s._release()), control(std::exchange(s.control, nullptr)) {}

    template <typename U>
    requires std::is_constructible_v<U*, pointer>
    constexpr shared_ptr& operator=(shared_ptr<U> s) {
        using std::swap;
        swap(ptr, s.ptr);
        swap(control, s.control);
        return *this;
    }

    // non array getter
    constexpr value_type* get() const noexcept requires ( !is_array ) {
        return ptr;
    }

    constexpr value_type* operator->() const noexcept requires ( !is_array ) {
        return ptr;
    }

    // array getter
    constexpr value_type& operator[](size_t i) const requires is_array {
        return ptr[i];
    }
};

template<class T, class Deleter = std::default_delete<T>>
requires ValidDeleter<Deleter, T>
class unique_ptr {
private:
    using value_type = std::remove_extent_t<T>;
    using pointer = value_type*;
    static constexpr bool is_array = std::is_array_v<T>;

    pointer ptr = nullptr;
    [[no_unique_address]] Deleter deleter = Deleter(); // EBO

    constexpr void _deleter() noexcept {
        deleter(ptr);
        ptr = nullptr;
    }

    //! note syntax
    // // friend class
    // template <typename U>
    // friend class unique_ptr;

public:
    constexpr unique_ptr() = default;

    constexpr explicit unique_ptr(pointer p, Deleter d = Deleter()) noexcept : ptr(p), deleter(d)
    {
    }

    constexpr ~unique_ptr() {
        _deleter();
    }

    unique_ptr(const unique_ptr&) = delete;
    unique_ptr& operator=(const unique_ptr&) = delete;

    // upcasting move!
    template<typename U>
    requires std::is_convertible_v<U*, pointer>
    constexpr unique_ptr(unique_ptr<U>&& o) noexcept : ptr(
        static_cast<pointer>(o.release())
    ) {}

    template<typename U>
    requires std::is_convertible_v<U*, pointer>
    constexpr unique_ptr &operator=(unique_ptr<U>&& o) noexcept {
        // std::swap(ptr, o.ptr); // easy
        // alternative:
        if (this != &o) {
            _deleter();
            ptr = static_cast<pointer>(o.release());
        }
        return *this;
    }

    // non array deref
    constexpr value_type &operator*() const requires (!is_array)
    {
        return *(ptr);
    }
    
    // non array getter
    constexpr value_type *operator->() const noexcept requires (!is_array)
    {
        return ptr;
    }

    // array deref
    constexpr value_type &operator[](size_t i) const requires is_array
    {
        return ptr[i];
    }

    // generic getter
    constexpr value_type *get() const noexcept {
        return ptr;
    }

    constexpr value_type *release() noexcept {
        return std::exchange(ptr, nullptr);
    }

    [[nodiscard]] constexpr explicit operator bool() const noexcept {
        return ptr != nullptr;
    }

    [[nodiscard]] constexpr bool operator==(std::nullptr_t) const noexcept {
        return ptr == nullptr;
    }
};

template<typename T, typename... Args>
requires (!std::is_array_v<T>) && std::is_constructible_v<T, Args...>

[[nodiscard("discarded unique_ptr")]]
constexpr unique_ptr<T> make_unique(Args&&... args) {
    return unique_ptr<T>(new T(std::forward<Args>(args)...));
}

template<typename T>
requires (std::is_unbounded_array_v<T>)
[[nodiscard("discarded unique_ptr")]]
constexpr unique_ptr<T> make_unique(std::size_t size) {
    return unique_ptr<T>(new std::remove_extent_t<T>[size]());
}

// ------------------------------------------------------------------------------

// test upcasting (derived to base)
struct Base { int x; };
struct Derived : Base {
    int y;
    constexpr Derived(int x, int y) : Base(x), y(y) {}
    constexpr ~Derived() = default;
};
struct FileHandler {
    std::string path;
    FILE* fd;

    constexpr explicit FileHandler(std::string _path) : path(_path), fd(std::fopen(path.c_str(), "r")) {}
};

constexpr bool compile_time_test1() {
    // ! cant do this in c++26
    // ! heap ptrs as compile time constants is not allowed
    // ! make them transient
    // constexpr auto p = make_unique<int>(10);
    // constexpr auto arr = make_unique<int[]>(12);

    auto* p_ptr = new int(10);
    auto* arr_ptr = new int[12]();
    auto* der_ptr = new Derived(6,7);

    auto p = unique_ptr<int>(p_ptr);
    auto arr = unique_ptr<int[]>(arr_ptr);
    auto der = unique_ptr<Derived>( der_ptr );

    unique_ptr<Base> base = std::move(der);

    unique_ptr<double> wrong;
    // * uncomment for pleasant compile error
    // wrong = std::move(der);

    if (*p != 10) return false;
    if (arr[5] != 0) return false;
    if (base->x != 6) return false;
    if (base == nullptr) return false;
    return true;
}

int main() {
    static_assert(compile_time_test1());

    {
        auto fh_deleter = [](FileHandler* fh) { std::printf("au revoir %s\n", fh->path.c_str()); if (fh && fh->fd) { std::fclose(fh->fd);} };
        auto fh = unique_ptr<FileHandler, decltype(fh_deleter)>( new FileHandler("uniq_ptr_full.cpp"), fh_deleter );
    }

    auto p = make_unique<int>(10);
    auto arr = make_unique<int[]>(12);
    std::for_each(arr.get(), arr.get() + 12, [](auto& i) { i = 2*i; });

    std::cout << *p << std::endl;
    std::cout << arr[5] << std::endl;
    return 0;
}