/*
 * C++ STL CONTAINERS: TAXONOMY, PHILOSOPHY, AND NON-TRIVIAL QUIRKS
 * 
 * This document maps the STL container family, their fundamental design
 * theses, and the non-trivial points you should internalize.
 * 
 * References:
 * - https://en.cppreference.com/w/cpp/container
 * - https://en.cppreference.com/w/cpp/container/vector
 * - https://en.cppreference.com/w/cpp/container/deque
 * - https://en.cppreference.com/w/cpp/container/list
 * - https://en.cppreference.com/w/cpp/container/map
 * - https://en.cppreference.com/w/cpp/container/set
 * - https://en.cppreference.com/w/cpp/container/unordered_map
 */

#include <iostream>
#include <vector>
#include <deque>
#include <algorithm>
#include <list>
#include <map>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <string>

// ============================================================================
// TAXONOMY OF CONTAINERS
// ============================================================================

/*
 * HIERARCHY:
 * 
 * Containers
 * ├── Sequence Containers (order of insertion preserved)
 * │   ├── vector (contiguous memory, random access)
 * │   ├── deque (chunked memory, random access at both ends)
 * │   ├── list (doubly-linked list, no random access)
 * │   ├── forward_list (singly-linked list, no random access)
 * │   └── string (contiguous, char-specialized)
 * │
 * ├── Associative Containers (ordered by key, no duplicates)
 * │   ├── set (unique values, ordered)
 * │   ├── map (key-value pairs, unique keys, ordered)
 * │   ├── multiset (values can repeat, ordered)
 * │   └── multimap (key-value pairs, keys can repeat, ordered)
 * │
 * ├── Unordered Associative Containers (hash-based, no order)
 * │   ├── unordered_set (unique values, hashed)
 * │   ├── unordered_map (key-value pairs, unique keys, hashed)
 * │   ├── unordered_multiset (values can repeat, hashed)
 * │   └── unordered_multimap (key-value pairs, keys can repeat, hashed)
 * │
 * └── Container Adapters (wrappers around other containers)
 *     ├── stack (LIFO)
 *     ├── queue (FIFO)
 *     └── priority_queue (heap)
 */

// ============================================================================
// PART 1: SEQUENCE CONTAINERS
// ============================================================================

/*
 * FUNDAMENTAL THESIS: Maintain insertion order. Trade random access speed
 * for insertion/deletion characteristics.
 * 
 * The key question: How do you balance random access performance with
 * insertion/deletion cost at different positions?
 */

// ============================================================================
// 1.1: VECTOR
// ============================================================================

/*
 * FUNDAMENTAL THESIS:
 * "Contiguous memory is king. Reallocate when necessary, but keep data
 * compact and cache-friendly."
 * 
 * DESIGN:
 * - Stores elements in contiguous memory (like a C array)
 * - Grows by doubling capacity (amortized O(1) push_back)
 * - Random access O(1)
 * - Insertion/deletion in middle: O(n) (must shift elements)
 * 
 * THE CRAZY POINT: Reallocation strategy
 * When vector exceeds capacity, it doesn't just allocate N+1 more slots.
 * It doubles the capacity. This seems wasteful (you might have 1M capacity
 * but only use 512K), but it means:
 * - For 10M inserts: ~25 reallocations (2^24 > 10M)
 * - Total element copies: O(n), not O(n^2)
 * - Even with copying cost, contiguity wins for cache
 * 
 * ANOTHER CRAZY POINT: Iterator invalidation
 * push_back() invalidates ALL iterators if reallocation happens.
 * But reserve() pre-allocates, so if you know size, call reserve()!
 * This is why you sometimes see people doing:
 *   vec.reserve(expected_size);
 *   // Now push_back won't invalidate iterators
 * 
 * THE RULE: Use vector as default. It's faster than list even for
 * insertions in the middle (cache locality beats algorithmic complexity).
 */

void demo_vector_quirk() {
    std::cout << "=== VECTOR: Reallocation Strategy ===\n";
    
    std::vector<int> v;
    std::cout << "  Initial capacity: " << v.capacity() << "\n";
    
    // Each push_back might trigger reallocation (doubling)
    for (int i = 0; i < 10; ++i) {
        v.push_back(i);
        if (v.size() == v.capacity()) {
            std::cout << "  Reallocation at size " << v.size() 
                      << ", new capacity: " << v.capacity() << "\n";
        }
    }
    
    std::cout << "  Final: size=" << v.size() << ", capacity=" << v.capacity() << "\n";
    
    // reserve() prevents reallocation
    std::vector<int> v2;
    v2.reserve(100);
    for (int i = 0; i < 10; ++i) {
        v2.push_back(i);
    }
    std::cout << "  With reserve(100): capacity remained " << v2.capacity() << "\n\n";
}

// ============================================================================
// 1.2: DEQUE
// ============================================================================

/*
 * FUNDAMENTAL THESIS:
 * "Efficient insertion/deletion at both ends. Trade off: slightly worse
 * cache locality than vector, but avoid the middle-insertion trap."
 * 
 * DESIGN:
 * - Chunked memory (not contiguous)
 * - Push/pop at front and back: O(1)
 * - Random access: O(1) (but with extra indirection)
 * - Insertion in middle: O(n) (like vector)
 * - No reallocation of entire container (incremental growth)
 * 
 * THE CRAZY POINT: Structure
 * deque is actually a "block map": an array of pointers to chunks.
 * When you grow, you add new chunks, not reallocate all data.
 * This explains why:
 * - push_back() and push_front() are both O(1)
 * - Iterators invalidate differently than vector
 * - Random access requires an extra level of indirection
 * 
 * THE RULE: Use deque if you frequently add/remove at BOTH ends.
 * Not suitable if you need contiguous memory (e.g., for C APIs).
 */

void demo_deque_quirk() {
    std::cout << "=== DEQUE: Chunked Growth ===\n";
    
    std::deque<int> d;
    
    // push_back() and push_front() both efficient
    d.push_back(1);
    d.push_back(2);
    d.push_front(0);
    d.push_front(-1);
    
    std::cout << "  After 4 ops (2 back, 2 front): ";
    for (int x : d) std::cout << x << " ";
    std::cout << "\n";
    
    std::cout << "  Unlike vector, deque doesn't reallocate all data\n";
    std::cout << "  It grows incrementally (chunks)\n\n";
}

// ============================================================================
// 1.3: LIST
// ============================================================================

/*
 * FUNDAMENTAL THESIS:
 * "Node-based storage. Any insertion/deletion is O(1) if you have an
 * iterator. But you lose random access and cache locality."
 * 
 * DESIGN:
 * - Doubly-linked list (each node has prev/next pointers)
 * - Insert/delete in middle: O(1) (if you have iterator)
 * - Access element at position N: O(n) (must traverse)
 * - Each element has overhead (two pointers per node)
 * - Iterators remain valid during modification (nodes don't move)
 * 
 * THE CRAZY POINT: Why is list almost never the right choice?
 * Modern CPUs have caches. Linked lists destroy cache locality.
 * A vector with occasional insertions beats a list, because:
 * - Vector: contiguous, cache-friendly, even if you copy elements
 * - List: scattered nodes, cache misses on every access
 * 
 * Benchmark: insert 10M elements into middle of container
 * - vector: might be FASTER than list (despite O(n) vs O(1) inserts!)
 * 
 * THE CRAZY POINT: Iterator stability
 * list() guarantees that iterators to OTHER elements remain valid
 * even during insertion/deletion. This is unique.
 * vector and deque can invalidate iterators.
 * 
 * THE RULE: Avoid list unless:
 * - You're on embedded systems without caches
 * - You need guaranteed iterator stability
 * Even then, consider a vector + sorting/searching
 */

void demo_list_quirk() {
    std::cout << "=== LIST: Iterator Stability ===\n";
    
    std::list<int> lst = {1, 2, 3, 4, 5};
    
    // Get iterator to element 3
    auto it = std::find(lst.begin(), lst.end(), (3));
    std::cout << "  Iterator points to: " << *it << "\n";
    
    // Insert new element
    lst.insert(it, 99);
    
    // Original iterator is still valid!
    std::cout << "  After insert, iterator still valid: " << *it << "\n";
    std::cout << "  List is now: ";
    for (int x : lst) std::cout << x << " ";
    std::cout << "\n\n";
}

// ============================================================================
// PART 2: ASSOCIATIVE CONTAINERS
// ============================================================================

/*
 * FUNDAMENTAL THESIS: "Maintain order by key. Use comparison function
 * for ordering. Trade speed for ordering guarantee."
 */

// ============================================================================
// 2.1: MAP and SET
// ============================================================================

/*
 * FUNDAMENTAL THESIS:
 * "Red-Black Tree (self-balancing BST). Always O(log n) lookup/insert/delete.
 * Side effect: elements come out sorted."
 * 
 * DESIGN:
 * - Internally: Red-Black Tree (balanced binary search tree)
 * - Lookup/insert/delete: O(log n)
 * - Elements iterated in sorted order (by key)
 * - Requires comparison operator (<)
 * 
 * THE CRAZY POINT: set<T> vs unordered_set<T> decision
 * - set: O(log n), always. Predictable. Sorted.
 * - unordered_set: O(1) average, O(n) worst case. Hash-dependent.
 * 
 * Many people think unordered_set is faster, but:
 * - For small sets: set is faster (tree overhead is low, O(log n) is fast)
 * - For large sets: depends on hash quality
 * - set is more cache-friendly (tree nodes linked logically, not hashed)
 * 
 * THE RULE: Default to map<K, V>, not unordered_map.
 * Optimize to unordered_map only if profiling shows slowness.
 * 
 * ANOTHER CRAZY POINT: Relationship between set and map
 * set<T> is just map<T, void> internally.
 * Both use the same Red-Black Tree structure.
 * set stores only the key, map stores key-value pair.
 */

void demo_map_vs_unordered() {
    std::cout << "=== MAP: Ordered, Predictable ===\n";
    
    std::map<int, std::string> m;
    m[3] = "three";
    m[1] = "one";
    m[2] = "two";
    
    std::cout << "  Inserted in order: 3, 1, 2\n";
    std::cout << "  Iteration order (sorted by key): ";
    for (auto [k, v] : m) {
        std::cout << k << " ";
    }
    std::cout << "\n  O(log n) guaranteed on all operations\n\n";
}

// ============================================================================
// PART 3: UNORDERED ASSOCIATIVE CONTAINERS
// ============================================================================

/*
 * FUNDAMENTAL THESIS:
 * "Hash tables. Average O(1) but worst-case O(n). No ordering.
 * Trade predictability for speed."
 * 
 * DESIGN:
 * - Internally: Hash table (array of buckets, collision resolution)
 * - Lookup/insert/delete: O(1) average, O(n) worst case
 * - Elements in arbitrary order (hash-dependent)
 * - Requires hash function
 * 
 * THE CRAZY POINT: Load factor and rehashing
 * Hash tables have a "load factor" (elements / buckets).
 * When load factor exceeds a threshold (usually 1.0):
 * - Container rehashes: creates bigger table, recomputes hashes
 * - ALL iterators become invalid
 * - This can be very expensive
 * 
 * You can call reserve() to pre-allocate buckets and avoid rehashing:
 *   unordered_map<K, V> m;
 *   m.reserve(expected_size);  // Pre-allocate to avoid rehashing
 * 
 * THE CRAZY POINT: Hash collisions in worst case
 * In worst case, if hash function is bad, all elements hash to same bucket.
 * Then you get O(n) lookup. This can happen with adversarial input.
 * That's why map (O(log n)) is safer than unordered_map.
 * 
 * THE RULE: Use map as default. unordered_map for large datasets
 * where you've verified hash function quality and can't afford O(log n).
 */

void demo_unordered_rehashing() {
    std::cout << "=== UNORDERED_MAP: Rehashing ===\n";
    
    std::unordered_map<int, int> um;
    
    std::cout << "  Initial bucket count: " << um.bucket_count() << "\n";
    std::cout << "  Load factor threshold: " << um.max_load_factor() << "\n";
    
    // Insert many elements to trigger rehashing
    for (int i = 0; i < 100; ++i) {
        um[i] = i * 2;
    }
    
    std::cout << "  After 100 inserts, bucket count: " << um.bucket_count() << "\n";
    std::cout << "  (Rehashing happened internally, all iterators invalid)\n\n";
}

// ============================================================================
// PART 4: THE KEY INSIGHT - WHEN TO USE WHAT
// ============================================================================

/*
 * THE DECISION TREE:
 * 
 * 1. Do you need to iterate in insertion order?
 *    YES → Sequence container (vector, deque, list)
 *    NO  → Associative container (map, set, unordered_map, unordered_set)
 * 
 * 2. (If sequence) How do you access elements?
 *    Random access (v[i]): vector or deque
 *    Insert at both ends: deque
 *    Insert in middle: list (but see cache warning!)
 *    Default: VECTOR
 * 
 * 3. (If associative) Do you need ordering?
 *    YES → map or set (O(log n), always)
 *    NO  → unordered_map or unordered_set (O(1) average, O(n) worst)
 *    Default: MAP (safer, more predictable)
 * 
 * 4. Do you need key-value pairs or just unique values?
 *    Key-value: map or unordered_map
 *    Just values: set or unordered_set
 * 
 * 5. Do you need to allow duplicate keys?
 *    NO → map, unordered_map, set, unordered_set
 *    YES → multimap, unordered_multimap, multiset, unordered_multiset
 */

// ============================================================================
// PART 5: THE PHILOSOPHY BENEATH THE PERFORMANCE
// ============================================================================

/*
 * The STL containers embody a core principle:
 * "Choose the right data structure for your access pattern."
 * 
 * This is NOT "use the fastest container." It's "use the container
 * that matches your use case."
 * 
 * vector:
 * - Philosophy: Contiguity beats everything (cache matters more than algorithmic complexity)
 * 
 * deque:
 * - Philosophy: Both ends equally important. Trade slight overhead for symmetry.
 * 
 * list:
 * - Philosophy: Maximum flexibility for middle insertions. (But this is rarely worth it.)
 * 
 * map/set:
 * - Philosophy: Ordering is valuable. O(log n) is acceptable and predictable.
 * 
 * unordered_map/set:
 * - Philosophy: Average case is worth the worst-case risk.
 * 
 * THE META-LESSON:
 * Bjarne Stroustrup's rule: "Default to vector. If that doesn't work,
 * know why it doesn't work, and pick something else."
 * 
 * This embodies the STL philosophy: don't optimize prematurely.
 * Start with the simplest, most general container (vector).
 * Profile. Optimize only when you have evidence.
 */

// ============================================================================
// MAIN: Demonstrate the quirks
// ============================================================================

int main() {
    std::cout << "\n"
              << "╔════════════════════════════════════════════════════╗\n"
              << "║  C++ STL CONTAINERS: DESIGN PHILOSOPHY & QUIRKS    ║\n"
              << "╚════════════════════════════════════════════════════╝\n\n";
    
    demo_vector_quirk();
    demo_deque_quirk();
    demo_list_quirk();
    demo_map_vs_unordered();
    demo_unordered_rehashing();
    
    std::cout << "╔════════════════════════════════════════════════════╗\n"
              << "║          CONTAINER SELECTION SUMMARY              ║\n"
              << "╚════════════════════════════════════════════════════╝\n\n"
              << "Default Choices (start here):\n"
              << "  Sequence:     std::vector\n"
              << "  Associative:  std::map\n"
              << "\n"
              << "Optimize only when profiling shows slowness:\n"
              << "  Sequence:     deque (both ends), list (rare)\n"
              << "  Associative:  unordered_map (average O(1) > O(log n))\n"
              << "\n"
              << "Key Insight: Cache locality beats algorithmic complexity\n"
              << "  (vector can outperform list for middle inserts!)\n\n";

    // ! CUSTOM
    std::vector<int> v{1,2,3};
    std::cout << sizeof(v) << std::endl;
    std::cout << sizeof(std::vector<int, std::allocator<int>>{}) << std::endl;
    
    return 0;
}

/*
 * NON-TRIVIAL POINTS TO INTERNALIZE:
 * 
 * 1. VECTOR REALLOCATION:
 *    - Doubles capacity (not incremental)
 *    - Amortized O(1) push_back (not O(n))
 *    - Call reserve() if you know size ahead of time
 *    - Invalidates ALL iterators on reallocation
 * 
 * 2. DEQUE GROWTH:
 *    - Chunked, not contiguous
 *    - O(1) at both ends (unlike vector which is O(n) at front)
 *    - Slightly slower random access than vector
 *    - More iterator stability than vector
 * 
 * 3. LIST IS ALMOST NEVER RIGHT:
 *    - Node-based, so cache-unfriendly
 *    - O(1) insert/delete if you have iterator, but O(n) to find it
 *    - Vector can beat list even with O(n) inserts (cache wins)
 *    - Only use if you need guaranteed iterator stability
 * 
 * 4. MAP > UNORDERED_MAP BY DEFAULT:
 *    - map is O(log n) always. Predictable.
 *    - unordered_map is O(1) average, O(n) worst. Hash-dependent.
 *    - For small/medium data, map is faster (lower tree overhead)
 *    - Only optimize to unordered_map if profiling demands it
 * 
 * 5. UNORDERED_MAP REHASHING:
 *    - When load factor exceeds threshold, ALL iterators invalidate
 *    - Call reserve() to pre-allocate and avoid rehashing
 *    - Hash collisions can degrade to O(n)
 *    - A bad hash function is worse than O(log n)
 * 
 * 6. SET INNER STRUCTURE:
 *    - set<T> is implemented as map<T, void>
 *    - Both use Red-Black Tree
 *    - set stores only key, map stores key-value pair
 *    - Both have same O(log n) performance
 * 
 * 7. ITERATOR INVALIDATION VARIES:
 *    - vector/deque: insertion/deletion can invalidate iterators
 *    - list: insertion/deletion never invalidates (except to erased element)
 *    - map/set: insertion/deletion never invalidates (except to erased element)
 *    - unordered_*: insertion invalidates if rehashing; deletion never
 * 
 * 8. CACHE LOCALITY DOMINATES ALGORITHMIC COMPLEXITY:
 *    - This is the most important lesson
 *    - A O(n) vector operation can beat O(log n) tree operation (cache wins)
 *    - A O(n) list operation can be slower than vector (cache misses)
 *    - Always consider cache when choosing containers
 */