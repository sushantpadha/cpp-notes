import std;
import std.compat;

template<typename T>
struct serialize_traits {
    static constexpr size_t encoded_size = sizeof(T);
};

template<>
struct serialize_traits<std::string> {
    static constexpr size_t encoded_size = 4;
};

template <typename T>
struct serialize_traits<T*> {
    // throw error
    static_assert(0, "Pointers are not supported");
};

template <typename T, size_t N>
struct serialize_traits<T[N]> {
    static constexpr size_t encoded_size = N * serialize_traits<T>::encoded_size;
};

// ==========================================
// Verification Tests
// ==========================================
int main()
{
    // 1. Test Primitives
    static_assert(serialize_traits<int>::encoded_size == 4, "Int should be 4 bytes");
    static_assert(serialize_traits<double>::encoded_size == 8, "Double should be 8 bytes");

    // 2. Test String metadata overhead
    static_assert(serialize_traits<std::string>::encoded_size == 4, "String protocol overhead should be 4");

    // 3. Test C-Style Arrays (Should compute recursively!)
    static_assert(serialize_traits<int[5]>::encoded_size == 20, "Array of 5 ints should be 20 bytes");
    static_assert(serialize_traits<std::string[3]>::encoded_size == 12, "Array of 3 strings should be 12 bytes");

    // 4. Test Pointer Protection
    // UNCOMMENT the line below. It should trigger your custom compile error!
    // constexpr size_t ptr_size = serialize_traits<int*>::encoded_size;

    std::cout << "All compile-time checks passed successfully!" << std::endl;
    return 0;
}
