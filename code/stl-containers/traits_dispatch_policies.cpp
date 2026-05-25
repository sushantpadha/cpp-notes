/*
 * TRAITS, TAG DISPATCH, EXECUTION POLICIES: OPERATIONAL SEMANTICS & INTERNALS
 * 
 * This file shows HOW these mechanisms work internally and what they do operationally.
 * Includes code examples, internal implementations, and semantics.
 */

#include <iostream>
#include <vector>
#include <list>
#include <iterator>
#include <memory>
#include <type_traits>
#include <cstddef>

// ============================================================================
// PART 1: ITERATOR_TRAITS - HOW THEY WORK INTERNALLY
// ============================================================================

/*
 * INTERNAL STRUCTURE:
 * The primary template extracts types FROM the iterator itself.
 */

// Primary template: extracts types from iterator
template<typename I>
struct my_iterator_traits {
    using value_type      = typename I::value_type;
    using difference_type = typename I::difference_type;
    using pointer         = typename I::pointer;
    using reference       = typename I::reference;
    using iterator_category = typename I::iterator_category;
};

// Partial specialization for raw pointers: pointers ARE random-access iterators
template<typename T>
struct my_iterator_traits<T*> {
    using value_type        = T;
    using difference_type   = std::ptrdiff_t;
    using pointer           = T*;
    using reference         = T&;
    using iterator_category = std::random_access_iterator_tag;
};

// Example: how std::reverse uses traits internally
template<typename BidirIter>
void my_reverse(BidirIter first, BidirIter last) {
    using Traits = std::iterator_traits<BidirIter>;
    using ValueType = typename Traits::value_type;
    
    // Example: swap using value_type extracted from traits
    while (first != last && first != --last) {
        ValueType tmp = *first;
        *first++ = *last;
        *last = tmp;
    }
}

// Demonstration: traits extraction
void demo_traits_extraction() {
    std::cout << "=== ITERATOR_TRAITS EXTRACTION ===\n";
    
    std::vector<int> v = {1, 2, 3, 4, 5};
    
    // Using std::iterator_traits to get value_type
    using VecIterTraits = std::iterator_traits<std::vector<int>::iterator>;
    using VecValueType = VecIterTraits::value_type;
    
    std::cout << "Vector iterator value_type: " << typeid(VecValueType).name() << "\n";
    
    // For pointers
    using PtrTraits = std::iterator_traits<int*>;
    using PtrValueType = PtrTraits::value_type;
    
    std::cout << "Pointer value_type: " << typeid(PtrValueType).name() << "\n";
    
    // Test reverse
    std::vector<int> test = {1, 2, 3, 4, 5};
    my_reverse(test.begin(), test.end());
    std::cout << "Reversed vector: ";
    for (int x : test) std::cout << x << " ";
    std::cout << "\n\n";
}

// ============================================================================
// PART 2: TAG DISPATCHING - ALGORITHM SELECTION
// ============================================================================

/*
 * OPERATIONAL SEMANTICS:
 * Get iterator_category from traits, use it to select overload at COMPILE TIME.
 * The compiler generates DIFFERENT CODE for each iterator type.
 * ZERO runtime dispatch overhead.
 */

// Forward declarations for tag dispatch
template<typename InputIter, typename Distance>
void advance_impl(InputIter& it, Distance d, std::input_iterator_tag);

template<typename BDIter, typename Distance>
void advance_impl(BDIter& it, Distance d, std::bidirectional_iterator_tag);

template<typename RAIter, typename Distance>
void advance_impl(RAIter& it, Distance d, std::random_access_iterator_tag);

// Generic advance: uses iterator_category to select implementation
template<typename Iter, typename Distance>
void my_advance(Iter& it, Distance d) {
    // Extract the category TAG from the iterator's traits
    using Category = typename std::iterator_traits<Iter>::iterator_category;
    
    // Use tag to select overload
    advance_impl(it, d, Category());
}

// Implementation for input iterators: can only go forward
template<typename InputIter, typename Distance>
void advance_impl(InputIter& it, Distance d, std::input_iterator_tag) {
    // O(d) complexity: must loop
    for (Distance i = 0; i < d; ++i) {
        ++it;
    }
    std::cout << "Used input_iterator implementation (O(d) loop)\n";
}

// Implementation for bidirectional: can go forward and backward
template<typename BDIter, typename Distance>
void advance_impl(BDIter& it, Distance d, std::bidirectional_iterator_tag) {
    // O(d) but smarter: can go backward if needed
    if (d >= 0) {
        while (d--) ++it;
    } else {
        while (d++) --it;
    }
    std::cout << "Used bidirectional_iterator implementation (can go backward)\n";
}

// Implementation for random-access: can jump directly
template<typename RAIter, typename Distance>
void advance_impl(RAIter& it, Distance d, std::random_access_iterator_tag) {
    // O(1) complexity: direct jump
    it += d;
    std::cout << "Used random_access_iterator implementation (O(1) jump)\n";
}

void demo_tag_dispatch() {
    std::cout << "=== TAG DISPATCHING: COMPILE-TIME ALGORITHM SELECTION ===\n";
    
    // Vector: random-access
    std::vector<int> v = {10, 20, 30, 40, 50};
    auto v_it = v.begin();
    std::cout << "Vector (random-access): ";
    my_advance(v_it, 3);
    std::cout << "Value at position: " << *v_it << "\n";
    
    // List: bidirectional
    std::list<int> lst = {10, 20, 30, 40, 50};
    auto lst_it = lst.begin();
    std::cout << "List (bidirectional): ";
    my_advance(lst_it, 2);
    std::cout << "Value at position: " << *lst_it << "\n";
    
    std::cout << "NOTE: Compiler generated DIFFERENT code for each type!\n";
    std::cout << "No runtime overhead for dispatch.\n\n";
}

// ============================================================================
// PART 3: WHY std::sort FAILS ON std::list
// ============================================================================

/*
 * OPERATIONAL SEMANTICS:
 * std::sort is ONLY specialized for random_access_iterator_tag.
 * When you try to pass std::list iterators (bidirectional_iterator_tag),
 * there is NO matching overload, so compile error.
 * This is intentional: prevents slow sorts on unsuitable containers.
 */

// Forward declaration
template<typename RAIter>
void sort_impl(RAIter first, RAIter last, std::random_access_iterator_tag);

// Simplified std::sort (only accepts random-access)
template<typename RAIter>
void my_sort(RAIter first, RAIter last) {
    // Uses iterator_category to verify it's random-access
    using Category = typename std::iterator_traits<RAIter>::iterator_category;
    
    // This only compiles if Category is random_access_iterator_tag
    // Otherwise, compiler error (no matching overload)
    sort_impl(first, last, Category());
}

template<typename RAIter>
void sort_impl(RAIter first, RAIter last, std::random_access_iterator_tag) {
    // Quicksort-like implementation using random access
    std::cout << "Sorting with random-access iterator (can use quicksort/introsort)\n";
    // (simplified: doesn't actually sort)
}

// No overload for bidirectional_iterator_tag or input_iterator_tag
// If you try to use them, compile error!

void demo_sort_restriction() {
    std::cout << "=== WHY std::sort REQUIRES RANDOM-ACCESS ITERATORS ===\n";
    
    std::vector<int> v = {5, 2, 8, 1, 9};
    std::cout << "Vector: ";
    my_sort(v.begin(), v.end());
    
    // This would NOT compile:
    // std::list<int> lst = {5, 2, 8, 1, 9};
    // my_sort(lst.begin(), lst.end());  // COMPILE ERROR!
    
    std::cout << "list.sort() instead uses std::bidirectional_iterator_tag\n";
    std::cout << "No matching overload for my_sort with bidirectional iterators.\n\n";
}

// ============================================================================
// PART 4: EXECUTION POLICIES - EMPTY TAG STRUCTS FOR DISPATCH
// ============================================================================

/*
 * OPERATIONAL SEMANTICS:
 * Execution policies are JUST EMPTY TAG STRUCTS.
 * They're used for OVERLOAD RESOLUTION, nothing more.
 * Different implementations exist for each policy.
 * The library decides which to use based on policy TYPE.
 */

// Simplified execution policy tags (empty structs)
struct sequential_policy { };
struct parallel_policy { };

// Algorithm overload for sequential policy
template<typename Iter>
void my_std_sort_impl(Iter first, Iter last, sequential_policy) {
    std::cout << "Sequential sort: single-threaded quicksort\n";
}

// Algorithm overload for parallel policy
template<typename Iter>
void my_std_sort_impl(Iter first, Iter last, parallel_policy) {
    std::cout << "Parallel sort: partition into chunks, use thread pool\n";
    std::cout << "  1. Partition range into N chunks\n";
    std::cout << "  2. Dispatch each chunk to thread pool\n";
    std::cout << "  3. Wait for all threads\n";
    std::cout << "  4. Merge results\n";
}

// Public interface: forward to overload based on policy TYPE
template<typename Policy, typename Iter>
void my_std_sort(Policy policy, Iter first, Iter last) {
    my_std_sort_impl(first, last, policy);
}

void demo_execution_policies() {
    std::cout << "=== EXECUTION POLICIES: TAG STRUCTS FOR DISPATCH ===\n";
    
    std::vector<int> v = {5, 2, 8, 1, 9};
    
    std::cout << "Sequential: ";
    my_std_sort(sequential_policy(), v.begin(), v.end());
    
    std::cout << "Parallel: ";
    my_std_sort(parallel_policy(), v.begin(), v.end());
    
    std::cout << "Implementation selected at COMPILE TIME based on policy TYPE.\n";
    std::cout << "ZERO runtime overhead for choosing which version to use.\n\n";
}

// ============================================================================
// PART 5: ALLOCATOR_TRAITS NORMALIZING INTERFACES
// ============================================================================

/*
 * OPERATIONAL SEMANTICS:
 * Allocators have different member functions.
 * allocator_traits provides a uniform interface:
 * - If allocator has construct(), use it
 * - Otherwise, use placement new
 * - Containers only use allocator_traits, never allocator directly
 */

// Example allocator with construct
struct MyAllocator {
    void construct(int* p, int value) {
        new (p) int(value);
        std::cout << "MyAllocator::construct called\n";
    }
};

// allocator_traits with default construct if not available
template<typename Alloc>
struct my_allocator_traits {
    // If Alloc has construct, use it. Otherwise, use placement new.
    // This is done via SFINAE or concepts in real implementation
    
    static void construct(Alloc& a, int* p, int value) {
        a.construct(p, value);
    }
};

void demo_allocator_traits_normalization() {
    std::cout << "=== ALLOCATOR_TRAITS: NORMALIZING INTERFACES ===\n";
    
    MyAllocator alloc;
    int storage[1];
    
    // Container doesn't call alloc.construct directly
    // It calls allocator_traits<MyAllocator>::construct
    // which handles the details
    my_allocator_traits<MyAllocator>::construct(alloc, storage, 42);
    std::cout << "Value: " << storage[0] << "\n\n";
}

// ============================================================================
// PART 6: ITERATOR OPERATIONS AND THEIR COSTS
// ============================================================================

void demo_iterator_operations_cost() {
    std::cout << "=== ITERATOR OPERATION COSTS (from traits) ===\n";
    
    std::vector<int> v(100);
    std::list<int> lst(100);
    
    std::cout << "Advancing iterator by 50:\n";
    
    // Vector: O(1) with iterator_category = random_access_iterator_tag
    auto v_it = v.begin();
    std::advance(v_it, 50);  // O(1): it += 50
    std::cout << "  vector advance: O(1) - direct jump\n";
    
    // List: O(50) with iterator_category = bidirectional_iterator_tag
    auto lst_it = lst.begin();
    std::advance(lst_it, 50);  // O(50): loop 50 times
    std::cout << "  list advance: O(n) - loop n times\n";
    
    std::cout << "std::advance calls advance_impl with different code based on\n";
    std::cout << "the iterator_category extracted from iterator_traits.\n\n";
}

// ============================================================================
// MAIN
// ============================================================================

int main() {
    std::cout << "\n";
    std::cout << "╔════════════════════════════════════════════════════════════╗\n";
    std::cout << "║ TRAITS, TAG DISPATCH, POLICIES: OPERATIONAL SEMANTICS     ║\n";
    std::cout << "╚════════════════════════════════════════════════════════════╝\n\n";
    
    demo_traits_extraction();
    demo_tag_dispatch();
    demo_sort_restriction();
    demo_execution_policies();
    demo_allocator_traits_normalization();
    demo_iterator_operations_cost();
    
    std::cout << "╔════════════════════════════════════════════════════════════╗\n";
    std::cout << "║ KEY INSIGHTS                                              ║\n";
    std::cout << "╚════════════════════════════════════════════════════════════╝\n\n";
    
    std::cout << "1. TRAITS:\n";
    std::cout << "   - Extract type information from iterators/allocators\n";
    std::cout << "   - Primary template + specializations for different types\n";
    std::cout << "   - Specialization for pointers: pointers are random-access\n\n";
    
    std::cout << "2. TAG DISPATCH:\n";
    std::cout << "   - Extract iterator_category using iterator_traits\n";
    std::cout << "   - Use category to select algorithm implementation\n";
    std::cout << "   - Different code generated at COMPILE TIME for each type\n";
    std::cout << "   - ZERO runtime overhead for dispatch\n\n";
    
    std::cout << "3. WHY std::list CANT USE std::sort:\n";
    std::cout << "   - std::sort only specialized for random_access_iterator_tag\n";
    std::cout << "   - std::list has bidirectional_iterator_tag\n";
    std::cout << "   - No matching overload = compile error (intentional!)\n";
    std::cout << "   - std::list::sort() uses merge sort (optimized for linked lists)\n\n";
    
    std::cout << "4. EXECUTION POLICIES:\n";
    std::cout << "   - Empty tag structs used for overload selection\n";
    std::cout << "   - Different implementations for seq, par, par_unseq\n";
    std::cout << "   - Policy is a HINT, not a mandate\n";
    std::cout << "   - Implementation varies by compiler (MSVC ok, GCC needs TBB)\n\n";
    
    std::cout << "5. ALLOCATOR_TRAITS:\n";
    std::cout << "   - Normalizes allocator interfaces\n";
    std::cout << "   - Containers use allocator_traits, never allocator directly\n";
    std::cout << "   - Allows old allocators to work with new code\n\n";
    
    std::cout << "6. COMPILE-TIME OPTIMIZATION:\n";
    std::cout << "   - Traits + tag dispatch = compile-time algorithm selection\n";
    std::cout << "   - No virtual functions, no runtime overhead\n";
    std::cout << "   - Each container gets optimal algorithm\n";
    std::cout << "   - Type safety: wrong container = compile error\n\n";
    
    return 0;
}

/*
 * INTERNAL DESIGN PATTERNS:
 * 
 * 1. TRAITS ARE TEMPLATES WITH SPECIALIZATIONS:
 *    Primary template extracts from the type itself.
 *    Specializations for built-in types (pointers, arrays).
 *    This allows same algorithm to work with any container type.
 * 
 * 2. TAG DISPATCH IS COMPILE-TIME DISPATCH:
 *    Get iterator_category tag from traits.
 *    Use tag to select overload (function overloading).
 *    Compiler generates different code for different tags.
 *    No runtime "if" statements, no vtables.
 * 
 * 3. POLICIES ARE OVERLOAD RESOLUTION:
 *    Empty struct tag types distinguish policy overloads.
 *    Algorithm is specialized on policy type.
 *    Overload resolution picks the right implementation.
 *    Policy is just a type, implementation is explicit.
 * 
 * 4. ITERATOR_CATEGORY HIERARCHY:
 *    input < forward < bidirectional < random_access < contiguous
 *    Each level enables more efficient algorithms.
 *    std::sort needs random_access (binary search, indexing).
 *    std::list provides only bidirectional, so needs list.sort().
 * 
 * 5. ZERO-OVERHEAD ABSTRACTIONS:
 *    Traits? Compiled away.
 *    Tag dispatch? Resolved at compile time.
 *    Specializations? Generate optimal code.
 *    Result: same performance as hand-written for each type.
 */