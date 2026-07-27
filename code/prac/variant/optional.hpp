#include<type_traits>
#include<cstddef>
#include<memory>
#include<type_traits>

template <typename T>
struct manual_lifetime {
    static constexpr std::size_t size = sizeof(T);
    static constexpr std::size_t align = alignof(T);

    static constexpr bool is_nothrow_destructible = std::is_nothrow_destructible_v<T>;
    template<typename... Args>
    static constexpr bool is_nothrow_constructible = std::is_nothrow_constructible_v<T, Args...>;

    using value_type = T;
    using pointer = T*;

    alignas(align) std::byte data[size];

    constexpr manual_lifetime() = default;
    constexpr ~manual_lifetime() = default;

    manual_lifetime(const manual_lifetime&) = delete;
    manual_lifetime& operator=(const manual_lifetime&) = delete;
    manual_lifetime(manual_lifetime&& other) = delete;
    manual_lifetime& operator=(manual_lifetime&& other) = delete;

    // template<typename... Args>
    // constexpr explicit manual_lifetime(Args&&... args) noexcept(noexcept(construct(std::forward<Args>(args)...))) {
    //     construct(std::forward<Args>(args)...);
    // }

    template<typename Self>
    constexpr auto ptr(this Self&& self) noexcept {
        using ptr_t = std::conditional_t<std::is_const_v<Self>, const T*, T*>;
        return std::launder(reinterpret_cast<ptr_t>(self.data));
    }

    template<typename Self>
    constexpr auto&& get(this Self&& self) {
        return *std::forward<Self>(self).ptr();
    }

    template<typename... Args>
    constexpr value_type& construct(Args&&... args) noexcept(is_nothrow_constructible<Args...>) {
        // M1 placement new
        // M2 construct_at
        return *(std::construct_at(ptr(), std::forward<Args>(args)...));
    }

    constexpr void destroy() noexcept(is_nothrow_destructible) {
        std::destroy_at(ptr());
    }
};

template<typename T>
class optional {
private:
    using storage_type = manual_lifetime<T>;
    storage_type storage;
    bool engaged;

    template<typename O>
    constexpr void construct_from(O&& o) noexcept(noexcept(storage.construct(std::forward<O>(o).storage.get()))) {
        if (o.engaged) {
            storage.construct(std::forward<O>(o).storage.get());
        }
        engaged = o.engaged; // set after
    }

    template<typename O>
    constexpr void assign_from(O&& o) {
        if (engaged && o.engaged) {
            *(*this) = *std::forward<O>(o);
            // ! basic (not strong) exception safety: if above assignment fails, we don't reset engaged and do an extraneous delete
            // ! this is what std::optional does
            // ! strong would be to copy and swap - expensive
        } else if (engaged) {
            reset();
        } else if (o.engaged) {
            construct_from(std::forward<O>(o));
        }
    }

public:
    constexpr optional() : engaged(false) {}

    // ! will compete with copy/move ctor
    // ! using concepts to prevent that
    template<typename... Args>
    requires std::is_constructible_v<T, Args...>
        && (!(sizeof...(Args)==1 && (std::same_as<std::remove_cvref_t<Args>, optional> && ...)))
    constexpr explicit optional(Args&&... args) noexcept(noexcept(storage.construct(std::forward<Args>(args)...)))
        : engaged(true) {
        storage.construct(std::forward<Args>(args)...);
    }

    constexpr void reset() noexcept(noexcept(storage.destroy())) {
        if (engaged) storage.destroy();
        engaged = false;
    }

    constexpr ~optional() {
        reset();
    }

    constexpr explicit operator bool() const noexcept {
        return engaged;
    }

    template <typename Self>
    constexpr auto&& operator*(this Self&& self) noexcept(noexcept(std::forward<Self>(self).storage.get())) {
        return std::forward<Self>(self).storage.get();
    }

    constexpr optional(const optional& o) noexcept(noexcept(construct_from(std::forward<const optional&>(o)))) {
        construct_from(std::forward<const optional&>(o));
    }

    constexpr optional(optional&& o) noexcept(noexcept(construct_from(std::forward<optional&&>(o)))) {
        construct_from(std::forward<optional&&>(o));
    }

    constexpr optional& operator=(optional&& o) {
        if (this == &o) return *this;
        assign_from(std::forward<optional&&>(o));
        return *this;
    }

    // alternative: write a swap and change this type to optional
    constexpr optional& operator=(const optional& o) {
        if (this == &o) return *this;
        assign_from(std::forward<const optional&>(o));
        return *this;
    }
};
