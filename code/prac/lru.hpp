#include <concepts>
#include <list>
#include <map>
#include <type_traits>

template<typename Key, typename Value>
class lru_cache {
public:
    lru_cache(size_t cap) : capacity(cap), sz(0) {}

    template<typename Producer>
    requires std::invocable<Producer> && std::same_as<std::invoke_result_t<Producer>, Value>
    Value get_or_compute(const Key& key, Producer producer) {
        //cache hit
        auto found = mp.find(key);
        if (found != mp.end()) {
            auto& [value, it] = found->second;
            li.splice(li.end(), li, it);
            return value;
        }

        //cache miss
        Value val = producer();

        if (sz == capacity) {
            mp.erase(li.front());
            li.erase(li.begin());
            sz--;
        }

        li.push_back(key);
        mp.insert({key, {val, std::prev(li.end())}});
        sz++;
        return val;
    }

    size_t size() const {
        return sz;
    }

private:
    std::map<Key, std::pair<Value, typename std::list<Key>::iterator>> mp;
    std::list<Key> li;
    size_t sz;
    const size_t capacity;
};

template <typename F>
struct function_traits : function_traits<decltype(&F::operator())> {};

template <typename Ret, typename... Args>
struct function_traits<Ret(*)(Args...)> {
    using args_tuple = std::tuple<Args...>;
    using return_type = Ret;
};

template <typename T, typename Ret, typename... Args>
struct function_traits<Ret(T::*)(Args...)> {
    using args_tuple = std::tuple<Args...>;
    using return_type = Ret;
};

template <typename T, typename Ret, typename... Args>
struct function_traits<Ret(T::*)(Args...) const> {
    using args_tuple = std::tuple<Args...>;
    using return_type = Ret;
};

template <typename F, typename Ret, typename... Args>
class cached_function {
public:
    using args_tuple = std::tuple<Args...>;

    cached_function(F func, size_t capacity) : f(func), cache(capacity) {}

    Ret operator()(Args&&... args) {
        args_tuple key = std::make_tuple(args...);
        return cache.get_or_compute(key, [&](){return f(std::forward<Args>(args)...);});
    }

private:
    F f;
    lru_cache<args_tuple, Ret> cache;
};

template <typename F, typename Ret, typename ArgsTuple>
struct cached_function_maker;

template <typename F, typename Ret, typename... Args>
struct cached_function_maker<F, Ret, std::tuple<Args...>> {
    static cached_function<F, Ret, Args...> make(F f, size_t capacity) {
        return cached_function<F, Ret, Args...>(f, capacity);
    }
};

template <typename F>
auto make_cached(F f, size_t capacity = 128) {
    using traits = function_traits<F>;
    using return_type = typename traits::return_type;
    using args_tuple = typename traits::args_tuple;

    static_assert(!std::is_reference_v<return_type>, "caching does not support reference-returning functions");

    return cached_function_maker<F, return_type, args_tuple>::make(f, capacity);
}
