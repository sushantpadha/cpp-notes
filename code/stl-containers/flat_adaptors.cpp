/*
 * FLAT ADAPTORS (C++23): CACHE-FRIENDLY SORTED ASSOCIATIVE CONTAINERS
 * 
 * flat_map, flat_set, flat_multimap, flat_multiset
 * 
 * Core Insight:
 * Tree-based maps (std::map) have poor cache locality due to scattered nodes.
 * flat_map trades O(log n) insertion/deletion for BETTER CACHE in lookups/iteration.
 * 
 * Use case: READ-HEAVY workloads where lookup speed matters more than insert/delete.
 */

#include <iostream>
#include <vector>
#include <map>
#include <algorithm>
#include <memory>

// ============================================================================
// PART 1: WHY CACHE LOCALITY MATTERS MORE THAN BIG-O
// ============================================================================

/*
 * THE PROBLEM WITH std::map:
 * 
 * std::map uses RED-BLACK TREE (balanced binary search tree).
 * Memory layout:
 * 
 *     Node A
 *     /    \
 *   Node B  Node C
 *   /   \
 * Node D Node E
 * 
 * In memory: scattered across heap
 * Node A at 0x1000
 * Node B at 0x5000  (far away!)
 * Node C at 0x3000
 * Node D at 0x2000
 * Node E at 0x7000
 * 
 * Lookup traversal: A -> B -> D
 * Cache misses: EVERY pointer jump likely misses cache
 * CPU stalls waiting for memory
 * 
 * PERFORMANCE REALITY:
 * For small/medium maps, traversing scattered tree is SLOWER
 * than binary search on contiguous vector (even though binary search = O(log n))
 * 
 * CACHE HIERARCHY:
 * L1: 32KB, 4-cycle latency
 * L2: 256KB, 12-cycle latency
 * L3: 8MB, 40-cycle latency
 * RAM: 40-100 cycle latency
 * 
 * One cache miss = 10-100 CPU cycles wasted.
 * Contiguous memory: next element already in cache (HUGE win)
 */

void explain_cache_problem() {
    std::cout << "=== CACHE LOCALITY: WHY FLAT > TREE ===\n\n";
    
    std::cout << "std::map<K,V> with tree layout:\n";
    std::cout << "  Node at 0x1000: left ptr to 0x5000, right ptr to 0x3000\n";
    std::cout << "  Node at 0x5000: left ptr to 0x2000, right ptr to 0x7000\n";
    std::cout << "  Node at 0x3000: children ...\n";
    std::cout << "  ...\n";
    std::cout << "  Lookup trace: 0x1000 -> 0x5000 -> 0x2000\n";
    std::cout << "  Cache misses: EVERY jump likely misses L1/L2 cache\n";
    std::cout << "  Stalls: 40-100 cycles per miss\n\n";
    
    std::cout << "flat_map with vector layout:\n";
    std::cout << "  [elem0@0x1000] [elem1@0x1024] [elem2@0x1048] [elem3@0x106c]\n";
    std::cout << "  Binary search: check elem1, then elem2/3\n";
    std::cout << "  All elements in single cache line!\n";
    std::cout << "  Cache misses: ZERO (single L1 cache fetch)\n\n";
}

// ============================================================================
// PART 2: FLAT_MAP INTERNAL STRUCTURE
// ============================================================================

/*
 * INTERNAL STRUCTURE (from C++23 standard):
 * 
 * template<class Key, class T, 
 *          class Compare = std::less<Key>,
 *          class KeyContainer = std::vector<Key>,
 *          class MappedContainer = std::vector<T>>
 * class flat_map {
 *     KeyContainer c_keys;      // Sorted vector of keys
 *     MappedContainer c_values;  // Vector of values (parallel to keys)
 *     Compare compare;
 * };
 * 
 * INVARIANT:
 * - c_keys is SORTED (binary searchable)
 * - c_keys.size() == c_values.size()
 * - c_values[i] corresponds to c_keys[i]
 * - No duplicate keys
 * 
 * MEMORY LAYOUT:
 * Separate vectors = better cache for key-only lookups
 * 
 * Option 1 (what flat_map does):
 * Keys:   [k0] [k1] [k2] [k3] [k4] [k5]  <- cache friendly for lookup
 * Values: [v0] [v1] [v2] [v3] [v4] [v5]  <- loaded separately if accessed
 * 
 * Option 2 (not used):
 * Pairs:  [(k0,v0)] [(k1,v1)] [(k2,v2)] ...
 *         -> forces loading both when only need key
 */

template<typename Key, typename Value>
class SimpleFlatMap {
private:
    std::vector<Key> keys_;
    std::vector<Value> values_;
    
public:
    SimpleFlatMap() = default;
    
    // Insert: O(n) due to shift, but no tree rebalancing
    void insert(const Key& k, const Value& v) {
        // Binary search for position
        auto it = std::lower_bound(keys_.begin(), keys_.end(), k);
        size_t pos = it - keys_.begin();
        
        if (it != keys_.end() && *it == k) {
            // Key exists, replace
            values_[pos] = v;
        } else {
            // Insert new
            keys_.insert(it, k);
            values_.insert(values_.begin() + pos, v);
        }
    }
    
    // Lookup: O(log n) binary search on contiguous memory
    Value* find(const Key& k) {
        auto it = std::lower_bound(keys_.begin(), keys_.end(), k);
        if (it != keys_.end() && *it == k) {
            size_t pos = it - keys_.begin();
            return &values_[pos];
        }
        return nullptr;
    }
    
    // Erase: O(n) due to shift
    void erase(const Key& k) {
        auto it = std::lower_bound(keys_.begin(), keys_.end(), k);
        if (it != keys_.end() && *it == k) {
            size_t pos = it - keys_.begin();
            keys_.erase(it);
            values_.erase(values_.begin() + pos);
        }
    }
    
    // Iterate: excellent cache locality
    void iterate() const {
        for (size_t i = 0; i < keys_.size(); i++) {
            std::cout << keys_[i] << "->" << values_[i] << " ";
        }
    }
    
    size_t size() const { return keys_.size(); }
};

void demo_flat_map_structure() {
    std::cout << "=== FLAT_MAP INTERNAL STRUCTURE ===\n\n";
    
    SimpleFlatMap<int, const char*> fm;
    fm.insert(3, "three");
    fm.insert(1, "one");
    fm.insert(2, "two");
    fm.insert(5, "five");
    
    std::cout << "After inserts: ";
    fm.iterate();
    std::cout << "\n\n";
    
    std::cout << "Memory layout:\n";
    std::cout << "  Keys:   [1] [2] [3] [5]  <- SORTED, contiguous\n";
    std::cout << "  Values: [one] [two] [three] [five]  <- parallel array\n\n";
    
    std::cout << "Lookup for key 3: binary search on keys (O(log n))\n";
    auto v = fm.find(3);
    std::cout << "Found: " << (v ? *v : "not found") << "\n\n";
    
    std::cout << "Iteration: walks keys & values sequentially (excellent cache)\n";
    std::cout << "Each element loads from cache, next element nearby\n\n";
}

// ============================================================================
// PART 3: OPERATION COMPLEXITY COMPARISON
// ============================================================================

/*
 * std::map (Red-Black Tree):
 *   Insert: O(log n)        - one rebalance, no shifts
 *   Delete: O(log n)        - one rebalance, no shifts
 *   Lookup: O(log n)        - tree traversal (cache misses!)
 *   Iterate: O(n)           - tree traversal (cache misses!)
 *   Memory: O(n) + pointers + metadata per node
 *   Best for: Frequent insertions/deletions with lookups
 *
 * flat_map (Sorted Vector):
 *   Insert: O(n)            - binary search O(log n) + vector shift O(n)
 *   Delete: O(n)            - find O(log n) + vector shift O(n)
 *   Lookup: O(log n)        - binary search on contiguous (few cache misses!)
 *   Iterate: O(n)           - walk vector sequentially (zero cache misses!)
 *   Memory: Minimal (just vectors)
 *   Best for: Lookups + iteration, rare insertions/deletions
 */

void complexity_comparison() {
    std::cout << "=== COMPLEXITY COMPARISON ===\n\n";
    
    std::cout << "std::map (Red-Black Tree):\n";
    std::cout << "  Insert:  O(log n)  [one tree rebalance, no shifts]\n";
    std::cout << "  Delete:  O(log n)  [one tree rebalance, no shifts]\n";
    std::cout << "  Lookup:  O(log n)  [tree traversal = scattered pointers]\n";
    std::cout << "  Iterate: O(n)      [in-order traversal = scattered pointers]\n";
    std::cout << "  Memory:  O(n) + per-node overhead (pointers, colors, parent)\n\n";
    
    std::cout << "flat_map (Sorted Vector Pair):\n";
    std::cout << "  Insert:  O(n)      [O(log n) search + O(n) vector shift]\n";
    std::cout << "  Delete:  O(n)      [O(log n) search + O(n) vector shift]\n";
    std::cout << "  Lookup:  O(log n)  [binary search on contiguous memory]\n";
    std::cout << "  Iterate: O(n)      [linear walk = cache-friendly]\n";
    std::cout << "  Memory:  O(n) minimal [just two vectors]\n\n";
    
    std::cout << "RULE OF THUMB:\n";
    std::cout << "Use flat_map when: lookups & iteration >> insertions/deletions\n";
    std::cout << "Use std::map when: frequent insertions/deletions matter\n\n";
}

// ============================================================================
// PART 4: CONSTRUCTION SEMANTICS - sorted_unique
// ============================================================================

/*
 * OPERATIONAL SEMANTICS:
 * 
 * flat_map provides TWO constructor modes:
 * 
 * 1. NORMAL (sorts and deduplicates):
 *    flat_map<K,V> m(keys, values);
 *    -> Sorts by keys
 *    -> Removes duplicates
 *    -> O(n log n) time
 * 
 * 2. PRESORTED (assumes already sorted with unique keys):
 *    flat_map<K,V> m(std::sorted_unique, keys, values);
 *    -> Does NOT sort
 *    -> Does NOT deduplicate
 *    -> O(n) time
 *    -> REQUIRES pre-sorted input!
 * 
 * From standard (cppreference):
 * "constructs from a pair of sorted_unique_t and two containers
 *  This constructor neither sorts nor removes duplicates"
 */

void demo_sorted_unique_semantics() {
    std::cout << "=== SORTED_UNIQUE CONSTRUCTION SEMANTICS ===\n\n";
    
    std::vector<int> keys_unsorted = {5, 1, 3, 2, 4};
    std::vector<const char*> vals_unsorted = {"five", "one", "three", "two", "four"};
    
    std::cout << "Unsorted keys:   5 1 3 2 4\n";
    std::cout << "Unsorted values: five one three two four\n\n";
    
    std::cout << "Option 1: Normal constructor (sorts + deduplicates):\n";
    std::cout << "  SimpleFlatMap<int, const char*> m(unsorted_keys, unsorted_vals);\n";
    std::cout << "  -> Sorts by keys: 1 2 3 4 5\n";
    std::cout << "  -> Removes duplicates\n";
    std::cout << "  -> O(n log n) time\n\n";
    
    std::vector<int> keys_sorted = {1, 2, 3, 4, 5};
    std::vector<const char*> vals_sorted = {"one", "two", "three", "four", "five"};
    
    std::cout << "Option 2: Presorted constructor (no sorting):\n";
    std::cout << "  SimpleFlatMap<int, const char*> m(sorted_unique, keys, vals);\n";
    std::cout << "  -> Assumes ALREADY sorted & unique\n";
    std::cout << "  -> No sorting, no deduplication\n";
    std::cout << "  -> O(n) time\n";
    std::cout << "  -> REQUIRES: input is sorted by operator<\n\n";
    
    std::cout << "PRACTICAL USE:\n";
    std::cout << "Presorted: batch-constructing from sorted data (fast)\n";
    std::cout << "Normal: inserting one-by-one, then bulk creation\n\n";
}

// ============================================================================
// PART 5: MEMORY LAYOUT BENEFITS
// ============================================================================

/*
 * PHYSICAL MEMORY LAYOUT:
 * 
 * std::map<int, string>:
 *     ┌─────────────────────────────┐
 *     │ Node (Red-Black Tree)       │
 *     │ ┌─────────────────────────┐ │
 *     │ │ left*   [0x5000]        │ │ 
 *     │ │ right*  [0x3000]        │ │  <- POINTERS = more memory
 *     │ │ parent* [0x2000]        │ │
 *     │ │ color   [RED]           │ │  <- METADATA
 *     │ │ key     [42]            │ │
 *     │ │ value   ["string"]      │ │
 *     │ └─────────────────────────┘ │
 *     └─────────────────────────────┘ <- scattered in heap
 *     
 *     ┌─────────────────────────────┐
 *     │ Node at 0x5000              │
 *     │ ┌─────────────────────────┐ │
 *     │ │ left*, right*, parent*  │ │ <- different cache line!
 *     │ │ key, value              │ │
 *     │ └─────────────────────────┘ │
 *     └─────────────────────────────┘
 * 
 * flat_map<int, string>:
 *     ┌─────────────────────────────────────┐
 *     │ KeyContainer (vector<int>)          │
 *     │ [42] [43] [44] [45] [46] ...        │  <- contiguous!
 *     └─────────────────────────────────────┘
 *     
 *     ┌─────────────────────────────────────┐
 *     │ MappedContainer (vector<string>)    │
 *     │ ["forty-two"] ["forty-three"] ...   │  <- contiguous!
 *     └─────────────────────────────────────┘
 * 
 * BENEFITS:
 * - Single cache line load gets multiple elements (flat_map)
 * - vs scattered node loads (std::map)
 * - Less memory per element (no node overhead)
 * - Better prefetching (hardware can predict linear access)
 */

void explain_memory_layout() {
    std::cout << "=== MEMORY LAYOUT BENEFITS ===\n\n";
    
    std::cout << "std::map node layout:\n";
    std::cout << "  Each node scattered in heap\n";
    std::cout << "  ┌─────────────────────┐\n";
    std::cout << "  │ left*  [0x5000]     │ <- pointer (8 bytes)\n";
    std::cout << "  │ right* [0x3000]     │ <- pointer (8 bytes)\n";
    std::cout << "  │ parent*[0x2000]     │ <- pointer (8 bytes)\n";
    std::cout << "  │ color  [RED]        │ <- metadata (1 byte)\n";
    std::cout << "  │ key    [42]         │ <- actual data\n";
    std::cout << "  │ value  [string]     │ <- actual data\n";
    std::cout << "  └─────────────────────┘ <- per-node overhead\n";
    std::cout << "  Next node at 0x5000 (cache miss!)\n\n";
    
    std::cout << "flat_map vector layout:\n";
    std::cout << "  Keys contiguous:   [1] [2] [3] [4] [5] ...\n";
    std::cout << "  Values contiguous: [a] [b] [c] [d] [e] ...\n";
    std::cout << "  Single L1 fetch: 8+ elements in cache simultaneously\n";
    std::cout << "  No metadata, no per-element overhead\n\n";
    
    std::cout << "For N=1000 elements:\n";
    std::cout << "  std::map:  pointers + metadata = 25+ bytes per node\n";
    std::cout << "  flat_map:  just the data itself\n";
    std::cout << "  Memory: 25+ KB overhead vs flat_map's minimal\n\n";
}

// ============================================================================
// PART 6: CONSTRUCTION FROM EXISTING CONTAINERS
// ============================================================================

/*
 * COMMON PATTERN:
 * People often need to convert map-like data to sorted vectors:
 * 
 * OLD WAY (pre-C++23):
 *     std::map<K,V> m;
 *     m[key1] = val1;
 *     m[key2] = val2;
 *     // ... lots of insertions ...
 *     
 *     // Now need fast lookups, so convert to vectors:
 *     std::vector<K> keys;
 *     std::vector<V> vals;
 *     for (auto& [k,v] : m) {
 *         keys.push_back(k);
 *         vals.push_back(v);
 *     }
 *     // Now binary search manually... awkward!
 * 
 * NEW WAY (C++23):
 *     std::vector<K> keys;
 *     std::vector<V> vals;
 *     // ... populate somehow ...
 *     std::flat_map<K,V> fm(keys, vals);  // Done!
 *     
 *     // Or if already sorted:
 *     std::flat_map<K,V> fm(std::sorted_unique, keys, vals);
 */

void demo_construction_patterns() {
    std::cout << "=== CONSTRUCTION PATTERNS ===\n\n";
    
    std::cout << "Pattern 1: From unsorted vectors (sorting needed):\n";
    std::cout << "  std::vector<int> keys = {5, 1, 3, 2};\n";
    std::cout << "  std::vector<string> vals = {\"five\", \"one\", \"three\", \"two\"};\n";
    std::cout << "  SimpleFlatMap<int, string> fm(keys, vals);\n";
    std::cout << "  -> Internally sorts and deduplicates\n";
    std::cout << "  -> O(n log n) setup, then O(log n) lookups\n\n";
    
    std::cout << "Pattern 2: From pre-sorted vectors (no sorting):\n";
    std::cout << "  std::vector<int> keys = {1, 2, 3, 4};\n";
    std::cout << "  std::vector<string> vals = {\"one\", \"two\", \"three\", \"four\"};\n";
    std::cout << "  SimpleFlatMap<int, string> fm(sorted_unique, keys, vals);\n";
    std::cout << "  -> No sorting, just validates unique\n";
    std::cout << "  -> O(n) setup\n\n";
    
    std::cout << "Pattern 3: Initializer list:\n";
    std::cout << "  SimpleFlatMap<int, string> fm({{1,\"one\"}, {2,\"two\"}, {3,\"three\"}});\n";
    std::cout << "  -> Sorts during construction\n\n";
}

// ============================================================================
// MAIN
// ============================================================================

int main() {
    std::cout << "\n";
    std::cout << "╔════════════════════════════════════════════════════════════╗\n";
    std::cout << "║ FLAT ADAPTORS: CACHE-FRIENDLY SORTED CONTAINERS (C++23)   ║\n";
    std::cout << "╚════════════════════════════════════════════════════════════╝\n\n";
    
    explain_cache_problem();
    demo_flat_map_structure();
    complexity_comparison();
    demo_sorted_unique_semantics();
    explain_memory_layout();
    demo_construction_patterns();
    
    std::cout << "╔════════════════════════════════════════════════════════════╗\n";
    std::cout << "║ SUMMARY: WHY FLAT ADAPTORS EXIST                          ║\n";
    std::cout << "╚════════════════════════════════════════════════════════════╝\n\n";
    
    std::cout << "PROBLEM:\n";
    std::cout << "  std::map uses scattered tree nodes across heap\n";
    std::cout << "  Every lookup/iteration causes CPU cache misses\n";
    std::cout << "  Cache misses cost 10-100 CPU cycles (huge!)\n";
    std::cout << "  Big-O says O(log n) lookup, but practical speed is terrible\n\n";
    
    std::cout << "SOLUTION:\n";
    std::cout << "  flat_map stores keys in sorted vector\n";
    std::cout << "  Values in parallel vector\n";
    std::cout << "  Binary search still O(log n), but on contiguous memory\n";
    std::cout << "  Elements in same cache line => zero cache misses\n";
    std::cout << "  Iteration is O(n) with perfect cache locality\n\n";
    
    std::cout << "TRADEOFF:\n";
    std::cout << "  Better: lookups (fewer cache misses)\n";
    std::cout << "  Better: iteration (cache-friendly)\n";
    std::cout << "  Better: memory footprint (no node overhead)\n";
    std::cout << "  Worse: insertion (O(n) due to vector shift)\n";
    std::cout << "  Worse: deletion (O(n) due to vector shift)\n\n";
    
    std::cout << "WHEN TO USE:\n";
    std::cout << "  Read-heavy: flat_map (lookups >> inserts)\n";
    std::cout << "  Write-heavy: std::map (inserts/deletes matter)\n";
    std::cout << "  Hybrid: profile and measure (cache impact often wins)\n\n";
    
    std::cout << "FLAT_SET vs FLAT_MAP:\n";
    std::cout << "  flat_set: single sorted vector of keys only\n";
    std::cout << "  flat_map: two vectors (keys + values) kept in sync\n";
    std::cout << "  flat_multiset/flat_multimap: allow duplicate keys\n\n";
    
    std::cout << "CONSTRUCTION:\n";
    std::cout << "  flat_map(keys, values): sorts + deduplicates O(n log n)\n";
    std::cout << "  flat_map(sorted_unique, keys, values): trusts presorted O(n)\n";
    std::cout << "  Use sorted_unique when you KNOW input is sorted!\n\n";
    
    std::cout << "CACHE REALITY:\n";
    std::cout << "  L1 cache: 32KB, 4-cycle latency\n";
    std::cout << "  L3 cache: 8MB, 40-cycle latency\n";
    std::cout << "  RAM: 40-100 cycle latency\n";
    std::cout << "  One cache miss = 10-100 cycles wasted\n";
    std::cout << "  Contiguous memory: next element ALREADY in cache\n";
    std::cout << "  This trumps O(log n) vs O(n) for small/medium data\n\n";
    
    return 0;
}

/*
 * INTERNAL DESIGN POINTS:
 * 
 * 1. SEPARATE KEY/VALUE VECTORS:
 *    Why not single vector<pair<K,V>>?
 *    Because binary search only needs keys.
 *    If you load pair, you load value too (cache waste).
 *    Separate vectors: only load keys for lookup.
 *    Load values only when you access them.
 * 
 * 2. SORTED INVARIANT:
 *    Always kept sorted by key.
 *    Enables binary search O(log n).
 *    No dynamic rebalancing (unlike tree).
 *    But every insert/delete requires shift.
 * 
 * 3. PRESORTED OPTIMIZATION (sorted_unique):
 *    Constructor can skip sorting if you PROMISE presorted.
 *    Saves O(n log n) -> O(n) for initial construction.
 *    Useful for batch initialization from sorted source.
 *    CONTRACT: caller must ensure uniqueness!
 * 
 * 4. MEMORY LAYOUT:
 *    No pointers, no per-node metadata.
 *    Just two contiguous arrays.
 *    Smaller total memory than std::map.
 *    Better for cache prefetching.
 * 
 * 5. ITERATOR STABILITY:
 *    Pointers/references INVALIDATED on insert/delete.
 *    Unlike std::map which only invalidates erased iterators.
 *    Consequence of vector-based storage (like std::vector).
 * 
 * 6. USE CASE CLASSIFICATION:
 *    DATA > 1000 elements + frequent edits -> std::map
 *    DATA < 100 elements + lookup-heavy -> flat_map (always)
 *    DATA 100-10000 elements -> benchmark both
 *    Cache locality often wins even for larger datasets.
 */