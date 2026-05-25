/*
 * NON-TRIVIAL CONTAINERS: OPERATIONAL SEMANTICS, INTERNALS, & EXAMPLES
 * 
 * inplace_vector, hive, adapters, spans, views with HOW they work.
 */

#include <iostream>
#include <vector>
#include <deque>
#include <list>
#include <stack>
#include <queue>
#include <string>
#include <string_view>
#include <array>
#include <memory>
#include <algorithm>

// ============================================================================
// PART 1: INPLACE_VECTOR INTERNALS & SEMANTICS
// ============================================================================

/*
 * INTERNAL STRUCTURE:
 * inplace_vector<T, N> stores storage like this:
 * 
 * class inplace_vector {
 *     alignas(T) unsigned char data[sizeof(T) * N];  // Raw storage
 *     size_t size_;  // Current number of elements
 * };
 * 
 * OPERATIONAL SEMANTICS:
 * - Elements constructed ON DEMAND as you insert (not like std::array)
 * - Storage is ON THE STACK (or inline in containing object)
 * - No heap allocation ever
 * - If you exceed capacity N, throw std::bad_alloc
 */

template<typename T, size_t N>
class SimpleInplaceVector {
private:
    alignas(T) unsigned char storage[sizeof(T) * N];
    size_t size_ = 0;
    
public:
    SimpleInplaceVector() = default;
    
    // Push element (trivially copyable version)
    void push_back(const T& value) {
        if (size_ >= N) {
            throw std::bad_alloc();
        }
        // Placement new: construct in-place in storage
        new (storage + size_ * sizeof(T)) T(value);
        size_++;
    }
    
    // Access element
    T& operator[](size_t i) {
        return *reinterpret_cast<T*>(storage + i * sizeof(T));
    }
    
    size_t size() const { return size_; }
    size_t capacity() const { return N; }
};

void demo_inplace_vector_semantics() {
    std::cout << "=== INPLACE_VECTOR: STACK-ALLOCATED DYNAMIC ARRAY ===\n";
    
    SimpleInplaceVector<int, 5> vec;
    vec.push_back(10);
    vec.push_back(20);
    vec.push_back(30);
    
    std::cout << "Size: " << vec.size() << ", Capacity: " << vec.capacity() << "\n";
    std::cout << "Elements: ";
    for (size_t i = 0; i < vec.size(); i++) {
        std::cout << vec[i] << " ";
    }
    std::cout << "\n";
    
    std::cout << "Storage: INLINE (stack), not heap\n";
    std::cout << "Exceeding capacity throws std::bad_alloc\n";
    std::cout << "Perfect for: embedded systems, real-time, game engines\n\n";
}

// ============================================================================
// PART 2: HIVE INTERNALS & SEMANTICS
// ============================================================================

/*
 * INTERNAL STRUCTURE:
 * hive<T> uses "jump-counting skipfield" pattern:
 * 
 * - Stores elements in BLOCKS (like deque chunks)
 * - Each block has elements + skipfield (marks deleted slots)
 * - Deleted element: mark slot as "deleted", DON'T deallocate
 * - Later insertions: reuse deleted slots
 * - Iterator skip: O(1) jump over deleted slots using skipfield
 * 
 * Example block:
 * [elem0] [elem1] [deleted] [elem3] [elem4]
 *   ^       ^         x        ^       ^
 * skipfield tracks which are deleted, allows O(1) skip
 * 
 * OPERATIONAL SEMANTICS:
 * - Insertion: O(1) amortized (reuse deleted slots or append)
 * - Deletion: O(1) mark deleted (NOT deallocate)
 * - Iteration: Good cache (contiguous blocks) + O(1) skip deleted
 * - Pointer stability: Guaranteed (elements never move)
 * - Unordered: iteration order is implementation-defined
 */

// Simplified hive illustration (not full implementation)
template<typename T>
class SimpleHive {
private:
    struct Element {
        T value;
        bool is_deleted = false;
    };
    
    std::vector<Element> storage;
    
public:
    // Insert: O(1)
    void insert(const T& value) {
        // Find deleted slot to reuse
        for (auto& elem : storage) {
            if (elem.is_deleted) {
                elem.value = value;
                elem.is_deleted = false;
                return;
            }
        }
        // No deleted slot, append
        storage.push_back({value, false});
    }
    
    // Erase: O(1) mark as deleted
    void erase_value(const T& value) {
        for (auto& elem : storage) {
            if (!elem.is_deleted && elem.value == value) {
                elem.is_deleted = true;
                return;
            }
        }
    }
    
    // Iterate, skipping deleted
    void iterate() const {
        for (const auto& elem : storage) {
            if (!elem.is_deleted) {
                std::cout << elem.value << " ";
            }
        }
    }
};

void demo_hive_semantics() {
    std::cout << "=== HIVE: POINTER STABILITY + CACHE LOCALITY ===\n";
    
    SimpleHive<int> hive;
    hive.insert(10);
    hive.insert(20);
    hive.insert(30);
    
    std::cout << "After insert(10, 20, 30): ";
    hive.iterate();
    std::cout << "\n";
    
    hive.erase_value(20);  // O(1) mark deleted
    std::cout << "After erase(20): ";
    hive.iterate();
    std::cout << "\n";
    
    hive.insert(25);  // O(1) reuse deleted slot
    std::cout << "After insert(25) [reused slot]: ";
    hive.iterate();
    std::cout << "\n";
    
    std::cout << "Pointers to non-erased elements remain valid.\n";
    std::cout << "Unordered, but good cache (blocks are contiguous).\n";
    std::cout << "vs list: better cache locality\n";
    std::cout << "vs vector: pointer stability\n\n";
}

// ============================================================================
// PART 3: CONTAINER ADAPTERS INTERNALS & SEMANTICS
// ============================================================================

/*
 * INTERNAL STRUCTURE (example for stack):
 * 
 * template<typename T, typename Container = std::deque<T>>
 * class stack {
 *     Container c;  // underlying container (hidden from user)
 * public:
 *     void push(const T& x) { c.push_back(x); }
 *     void pop() { c.pop_back(); }
 *     T& top() { return c.back(); }
 * };
 * 
 * OPERATIONAL SEMANTICS:
 * - Adapter delegates to underlying container
 * - Restricts interface to enforce semantics (LIFO/FIFO/heap)
 * - No iterators (intentional)
 * - Underlying container is CUSTOMIZABLE but affects performance
 * 
 * PRIORITY_QUEUE INTERNALS (binary heap):
 * - Stored in underlying container (vector by default)
 * - Heap structure: parent at index i, children at 2i+1, 2i+2
 * - Push: append, bubble up (O(log n))
 * - Pop: remove root, move last to root, bubble down (O(log n))
 * - Top: access root (O(1))
 */

// Manual priority_queue demonstration with actual heap operations
template<typename T, typename Container = std::vector<T>, typename Compare = std::less<T>>
class SimplePriorityQueue {
private:
    Container c;
    Compare cmp;
    
    // Bubble up from index i to maintain heap property
    void bubble_up(size_t i) {
        while (i > 0) {
            size_t parent = (i - 1) / 2;
            if (!cmp(c[parent], c[i])) break;  // heap property satisfied
            std::swap(c[i], c[parent]);
            i = parent;
        }
    }
    
    // Bubble down from index i to maintain heap property
    void bubble_down(size_t i) {
        while (true) {
            size_t largest = i;
            size_t left = 2 * i + 1;
            size_t right = 2 * i + 2;
            
            if (left < c.size() && cmp(c[largest], c[left]))
                largest = left;
            if (right < c.size() && cmp(c[largest], c[right]))
                largest = right;
            
            if (largest == i) break;
            std::swap(c[i], c[largest]);
            i = largest;
        }
    }
    
public:
    void push(const T& value) {
        c.push_back(value);
        bubble_up(c.size() - 1);  // O(log n)
    }
    
    void pop() {
        if (!c.empty()) {
            std::swap(c[0], c[c.size() - 1]);
            c.pop_back();
            if (!c.empty()) bubble_down(0);  // O(log n)
        }
    }
    
    T& top() { return c[0]; }  // O(1)
    bool empty() const { return c.empty(); }
};

void demo_priority_queue_internals() {
    std::cout << "=== PRIORITY_QUEUE: BINARY HEAP INTERNALS ===\n";
    
    SimplePriorityQueue<int, std::vector<int>, std::greater<int>> pq;  // min-heap
    
    pq.push(5);   // Insert 5: append, bubble up
    pq.push(3);   // Insert 3: append, bubble up
    pq.push(7);   // Insert 7: append, bubble up
    pq.push(1);   // Insert 1: append, bubble up
    
    std::cout << "Inserted: 5, 3, 7, 1\n";
    std::cout << "Heap structure (min-heap):\n";
    
    while (!pq.empty()) {
        std::cout << pq.top() << " ";
        pq.pop();  // Remove root, move last to root, bubble down
    }
    std::cout << "\n";
    
    std::cout << "Push/pop: O(log n) bubble up/down\n";
    std::cout << "Top: O(1) root access\n";
    std::cout << "Comparator: controls max/min heap\n\n";
}

// ============================================================================
// PART 4: SPAN INTERNALS & SEMANTICS
// ============================================================================

/*
 * INTERNAL STRUCTURE:
 * 
 * span<T, N> (fixed-size):
 *     T* ptr;  (that's it!)
 * 
 * span<T> (dynamic-size):
 *     T* ptr;
 *     size_t size;
 * 
 * OPERATIONAL SEMANTICS:
 * - Non-owning reference to contiguous data
 * - Copy/move: O(1) (just pointers)
 * - Trivially copyable
 * - Can construct from:
 *   - Container (vector, array, etc)
 *   - C array
 *   - pointer + size
 *   - pointer + pointer (range)
 */

// Simplified span implementation
template<typename T>
class SimpleSpan {
private:
    T* ptr_;
    size_t size_;
    
public:
    // From container with contiguous data
    template<typename Container>
    explicit SimpleSpan(Container& c) 
        : ptr_(c.data()), size_(c.size()) {}
    
    // From pointer + size
    SimpleSpan(T* ptr, size_t size) 
        : ptr_(ptr), size_(size) {}
    
    // From C array
    template<size_t N>
    SimpleSpan(T (&arr)[N]) 
        : ptr_(arr), size_(N) {}
    
    const T& operator[](size_t i) const { return ptr_[i]; }
    const T* data() const { return ptr_; }
    size_t size() const { return size_; }
    
    // Subspan: return view of subsequence
    SimpleSpan subspan(size_t offset, size_t count) const {
        return SimpleSpan(ptr_ + offset, count);
    }
};

void demo_span_semantics() {
    std::cout << "=== SPAN: NON-OWNING CONTIGUOUS VIEW ===\n";
    
    // From vector
    std::vector<int> vec = {1, 2, 3, 4, 5};
    SimpleSpan<int> sp1(vec);
    std::cout << "From vector: size=" << sp1.size() << ", ptr=" << sp1.data() << "\n";
    
    // From C array
    int arr[3] = {10, 20, 30};
    SimpleSpan<int> sp2(arr);
    std::cout << "From array: size=" << sp2.size() << "\n";
    
    // From pointer + size
    SimpleSpan<int> sp3(vec.data(), 3);
    std::cout << "From ptr+size: size=" << sp3.size() << ", first=" << sp3[0] << "\n";
    
    // Subspan: O(1) view of subsequence
    auto sub = sp1.subspan(1, 2);
    std::cout << "Subspan [1,3): ";
    for (size_t i = 0; i < sub.size(); i++) {
        std::cout << sub[i] << " ";
    }
    std::cout << "\n";
    
    std::cout << "Copy/move: O(1) (just pointer + size)\n";
    std::cout << "No allocation, no copy of underlying data\n";
    std::cout << "Dangling span if original container destroyed\n\n";
}

// ============================================================================
// PART 5: RANGES VIEWS INTERNALS & SEMANTICS
// ============================================================================

/*
 * OPERATIONAL SEMANTICS:
 * 
 * Views use LAZY EVALUATION:
 * vec | filter(even) | transform(x*2) | take(3)
 * 
 * Does NOT:
 * 1. Create filtered vec
 * 2. Transform filtered
 * 3. Take from transformed
 * 
 * INSTEAD, uses PULL MODEL:
 * for (x : view)
 *   take asks transform for next
 *   transform asks filter for next
 *   filter asks vec for next
 *   Data flows left, control flows right
 * 
 * NO ALLOCATIONS until materialize (std::ranges::to<vector>)
 */

// Simple filter view to show lazy evaluation
template<typename Range, typename Predicate>
class SimpleFilterView {
private:
    Range& range_;
    Predicate pred_;
    
public:
    SimpleFilterView(Range& range, Predicate pred) 
        : range_(range), pred_(pred) {}
    
    // Iterator that skips non-matching elements
    struct iterator {
        typename Range::iterator it_;
        typename Range::iterator end_;
        Predicate pred_;
        
        iterator(typename Range::iterator it, 
                 typename Range::iterator end,
                 Predicate pred)
            : it_(it), end_(end), pred_(pred) {
            skip_non_matching();
        }
        
        void skip_non_matching() {
            while (it_ != end_ && !pred_(*it_)) {
                ++it_;
            }
        }
        
        auto operator*() { return *it_; }
        iterator& operator++() {
            ++it_;
            skip_non_matching();
            return *this;
        }
        bool operator!=(const iterator& other) const {
            return it_ != other.it_;
        }
    };
    
    iterator begin() {
        return iterator(range_.begin(), range_.end(), pred_);
    }
    
    iterator end() {
        return iterator(range_.end(), range_.end(), pred_);
    }
};

void demo_ranges_views_semantics() {
    std::cout << "=== RANGES VIEWS: LAZY EVALUATION ===\n";
    
    std::vector<int> v = {1, 2, 3, 4, 5, 6};
    
    // Filter view (lazy)
    auto is_even = [](int x) { return x % 2 == 0; };
    SimpleFilterView<std::vector<int>, decltype(is_even)> filtered(v, is_even);
    
    std::cout << "Original: 1 2 3 4 5 6\n";
    std::cout << "Filtered (even, lazy): ";
    
    // Iteration triggers lazy evaluation
    for (int x : filtered) {
        std::cout << x << " ";
    }
    std::cout << "\n";
    
    std::cout << "NO intermediate container created\n";
    std::cout << "Data pulled on-demand during iteration\n";
    std::cout << "Composable: filter | transform | take\n";
    std::cout << "Pull model: take asks filter, filter asks vector\n\n";
}

// ============================================================================
// MAIN
// ============================================================================

int main() {
    std::cout << "\n";
    std::cout << "╔════════════════════════════════════════════════════════════╗\n";
    std::cout << "║ NON-TRIVIAL CONTAINERS: OPERATIONAL SEMANTICS & INTERNALS ║\n";
    std::cout << "╚════════════════════════════════════════════════════════════╝\n\n";
    
    demo_inplace_vector_semantics();
    demo_hive_semantics();
    demo_priority_queue_internals();
    demo_span_semantics();
    demo_ranges_views_semantics();
    
    std::cout << "╔════════════════════════════════════════════════════════════╗\n";
    std::cout << "║ SUMMARY OF MECHANICS                                      ║\n";
    std::cout << "╚════════════════════════════════════════════════════════════╝\n\n";
    
    std::cout << "INPLACE_VECTOR:\n";
    std::cout << "  Storage: inline (stack), not heap\n";
    std::cout << "  Construction: on-demand with placement new\n";
    std::cout << "  Copy: O(n) copies all elements\n";
    std::cout << "  Use: embedded systems, real-time, known max size\n\n";
    
    std::cout << "HIVE:\n";
    std::cout << "  Storage: blocks (like deque) + skipfield\n";
    std::cout << "  Deletion: O(1) mark deleted, DON'T deallocate\n";
    std::cout << "  Reuse: later insertions reuse deleted slots\n";
    std::cout << "  Iteration: O(1) skip deleted using skipfield\n";
    std::cout << "  Use: pointer stability + cache locality\n\n";
    
    std::cout << "PRIORITY_QUEUE:\n";
    std::cout << "  Storage: vector arranged as binary heap\n";
    std::cout << "  Push: append, bubble up O(log n)\n";
    std::cout << "  Pop: root to tail, bubble down O(log n)\n";
    std::cout << "  Top: root access O(1)\n";
    std::cout << "  Structure: heap invariant maintained always\n\n";
    
    std::cout << "SPAN:\n";
    std::cout << "  Storage: just pointer(s) + size\n";
    std::cout << "  Copy: O(1) (no data copy)\n";
    std::cout << "  View: non-owning reference to contiguous data\n";
    std::cout << "  Subspan: O(1) view of subsequence\n";
    std::cout << "  Dangling: possible if original destroyed\n\n";
    
    std::cout << "RANGES VIEWS:\n";
    std::cout << "  Evaluation: LAZY (on-demand)\n";
    std::cout << "  Model: PULL (consumer asks producer)\n";
    std::cout << "  Allocation: ZERO until materialize\n";
    std::cout << "  Composable: filter | transform | take\n";
    std::cout << "  Cost: only what you iterate\n\n";
    
    return 0;
}

/*
 * KEY DESIGN PRINCIPLES:
 * 
 * 1. INPLACE_VECTOR: Stack allocation, no heap, deterministic
 *    Placement new: construct in pre-allocated storage
 *    Trade-off: capacity known at compile-time
 * 
 * 2. HIVE: Pointer stability without reallocation
 *    Skipfield: O(1) skip deleted slots during iteration
 *    Blocks: cache locality without individual allocs
 * 
 * 3. ADAPTERS: Restrict interface to enforce semantics
 *    Stack/Queue/PQueue delegate to underlying container
 *    Interface restriction prevents accidental misuse
 *    No iterators (intentional)
 * 
 * 4. SPAN: Non-owning reference, trivially copyable
 *    Just pointers + size
 *    Zero-cost abstraction for contiguous data
 * 
 * 5. RANGES VIEWS: Composition + lazy evaluation
 *    Pull model: consumer drives producer
 *    No intermediate allocations
 *    Only compute what's iterated
 */