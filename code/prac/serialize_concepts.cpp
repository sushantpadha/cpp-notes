#include <iostream>
#include <string>
#include <type_traits>

// ============================================================================
// 1. DEFINING THE CONCEPTS
// ============================================================================

// A helper concept to accurately target C-style arrays
template <typename T>
concept IsArray = std::is_array_v<T>;

// A helper concept to protect against pointers
template <typename T>
concept IsPointer = std::is_pointer_v<T>;

// ============================================================================
// 2. CONSTRAINED FUNCTIONS (THE IMPLEMENTATION)
// ============================================================================

// Category A: Catch pointers first and block them immediately.
template <IsPointer T> void get_encoded_size()
{
    // Because this function is explicitly constrained by a concept,
    // the static_assert only evaluates if a pointer type actually matches it!
    static_assert(!IsPointer<T>, "Pointers cannot be serialized safely over the network!");
}

// Category B: The general case for primitive/scalar types.
template <typename T> constexpr std::size_t get_encoded_size()
{
    return sizeof(T);
}

// Category C: Explicit match for std::string.
// This is "more constrained" than the general template for string arguments.
template <typename T>
    requires std::is_same_v<T, std::string>
constexpr std::size_t get_encoded_size()
{
    return 4; // Fixed protocol overhead metadata size
}

// Category D: C-Style Arrays.
// Uses std::extent_v to pull 'N' and recursively calls get_encoded_size for the element type.
template <IsArray T> constexpr std::size_t get_encoded_size()
{
    constexpr std::size_t N = std::extent_v<T>;
    using ElementType = std::remove_extent_t<T>;
    return N * get_encoded_size<ElementType>();
}

// ============================================================================
// 3. VERIFICATION TESTS
// ============================================================================
int main()
{
    // 1. Test Primitives
    static_assert(get_encoded_size<int>() == 4);
    static_assert(get_encoded_size<double>() == 8);

    // 2. Test String metadata overhead
    static_assert(get_encoded_size<std::string>() == 4);

    // 3. Test C-Style Arrays (Recursion happens smoothly)
    static_assert(get_encoded_size<int[5]>() == 20);
    static_assert(get_encoded_size<std::string[3]>() == 12);

    // 4. Test Pointer Protection
    // UNCOMMENT the line below to see a clean, modern concept-driven compiler error!
    // constexpr std::size_t ptr_size = get_encoded_size<int*>();

    std::cout << "All C++20 Concept validation checks passed successfully!" << std::endl;
    return 0;
}
