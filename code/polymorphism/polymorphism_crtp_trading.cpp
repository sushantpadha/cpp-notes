/*
 * POLYMORPHISM & CRTP: STATIC VS DYNAMIC + TRADING SYSTEMS DESIGN
 * 
 * Questions answered:
 * 1. What is polymorphism? Static or dynamic?
 * 2. Performance considerations of dynamic polymorphism
 * 3. CRTP with dynamic vs static polymorphism comparison
 * 4. CRTP tradeoffs
 * 5. Concepts for trading systems:
 *    - Trivially copyable for memcpy performance
 *    - Packet field detection (has sequence number)
 *    - Type traits for HFT systems
 * 
 * References: cppreference, vtable design, trivially_copyable requirements
 */

#include <iostream>
#include <vector>
#include <type_traits>
#include <memory>
#include <cstring>

// ============================================================================
// PART 1: WHAT IS POLYMORPHISM? STATIC VS DYNAMIC
// ============================================================================

/*
 * POLYMORPHISM = "many forms"
 * The ability of an object/function to take multiple forms.
 * 
 * TWO TYPES:
 * 
 * 1. STATIC (COMPILE-TIME) POLYMORPHISM:
 *    - Function/operator overloading
 *    - Templates
 *    - Resolved at COMPILE TIME
 *    - NO runtime cost
 *    - Different code generated for each type
 * 
 * 2. DYNAMIC (RUNTIME) POLYMORPHISM:
 *    - Virtual functions + inheritance
 *    - Resolved at RUNTIME
 *    - vtable lookup + indirect jump
 *    - 5-10 CPU cycles per call
 *    - Single code path handles multiple types
 * 
 * WHICH IS MORE COMMON?
 * - In modern performance-critical code: STATIC (templates, CRTP)
 * - In legacy OOP: DYNAMIC (virtual functions)
 * - In well-designed systems: both, used judiciously
 */

// Example 1: STATIC POLYMORPHISM (function overloading)
void process(int x) { std::cout << "Process int: " << x << "\n"; }
void process(double x) { std::cout << "Process double: " << x << "\n"; }
void process(const char* x) { std::cout << "Process string: " << x << "\n"; }

// Example 2: DYNAMIC POLYMORPHISM (virtual functions + inheritance)
class PacketHandler {
public:
    virtual ~PacketHandler() = default;
    virtual void handle_packet(const unsigned char* data, size_t len) = 0;
};

class MarketDataHandler : public PacketHandler {
public:
    void handle_packet(const unsigned char* data, size_t len) override {
        std::cout << "Handling market data (" << len << " bytes)\n";
    }
};

class OrderHandler : public PacketHandler {
public:
    void handle_packet(const unsigned char* data, size_t len) override {
        std::cout << "Handling order (" << len << " bytes)\n";
    }
};

void demo_polymorphism_types() {
    std::cout << "=== POLYMORPHISM: STATIC VS DYNAMIC ===\n\n";
    
    std::cout << "1. STATIC POLYMORPHISM (compile-time, function overloading):\n";
    process(42);           // Calls process(int)
    process(3.14);         // Calls process(double)
    process("hello");      // Calls process(const char*)
    std::cout << "Each call resolved at COMPILE TIME.\n";
    std::cout << "NO runtime dispatch cost.\n";
    std::cout << "Different code generated for each type.\n\n";
    
    std::cout << "2. DYNAMIC POLYMORPHISM (runtime, virtual functions):\n";
    std::vector<std::unique_ptr<PacketHandler>> handlers;
    handlers.push_back(std::make_unique<MarketDataHandler>());
    handlers.push_back(std::make_unique<OrderHandler>());
    
    unsigned char data[10] = {0};
    for (auto& h : handlers) {
        h->handle_packet(data, 10);  // Virtual dispatch at RUNTIME
    }
    std::cout << "Each call resolved at RUNTIME via vtable lookup.\n";
    std::cout << "Cost: vtable lookup + indirect jump (5-10 CPU cycles)\n";
    std::cout << "Same code path for all derived types.\n\n";
}

// ============================================================================
// PART 2: PERFORMANCE CONSIDERATIONS OF DYNAMIC POLYMORPHISM
// ============================================================================

/*
 * OVERHEAD OF VIRTUAL FUNCTION CALLS:
 * 
 * MEMORY OVERHEAD:
 * - Each object: +8 bytes for vptr (virtual function pointer)
 * - Each class: vtable (array of function pointers)
 * - Example: 1000 objects of 100-byte class = 8KB just for vptrs
 * 
 * CPU CYCLE OVERHEAD PER CALL:
 * - Non-virtual call: ~1-2 cycles (can be inlined)
 * - Virtual call: ~5-10 cycles
 *   * Load vptr from object: 1-2 cycles
 *   * Dereference to vtable: 1-2 cycles
 *   * Load function pointer from vtable: 1-2 cycles
 *   * Indirect jump to function: 1-2 cycles
 *   * CPU pipeline flush: 1-2 cycles
 * 
 * WHEN IT HURTS:
 * - Tight loops calling virtual function millions of times
 * - Latency-sensitive code (HFT, real-time systems)
 * - Cache misses from vtable lookups
 * 
 * CACHING PROBLEM:
 * - Non-virtual call: CPU predicts branch perfectly
 * - Virtual call: CPU can't predict, causes branch misprediction (10-20 cycles)
 * 
 * INLINING PROBLEM:
 * - Compiler CAN'T inline virtual function calls
 * - Lost optimization opportunity
 * 
 * COMPILER DEVIRTUALIZATION:
 * - Modern compilers can sometimes convert virtual to static:
 *   * If marked `final`
 *   * If compiler proves single implementation
 *   * Can save ~2-5% in optimized builds
 */

void explain_virtual_overhead() {
    std::cout << "=== VIRTUAL FUNCTION PERFORMANCE OVERHEAD ===\n\n";
    
    std::cout << "MEMORY COST:\n";
    std::cout << "  Each object with virtual function: +8 bytes vptr\n";
    std::cout << "  1 million objects: 8MB just for vptrs\n\n";
    
    std::cout << "CPU CYCLE COST PER CALL:\n";
    std::cout << "  Non-virtual:  1-2 cycles (can inline)\n";
    std::cout << "  Virtual:      5-10 cycles\n";
    std::cout << "    - Load vptr: 1-2 cycles\n";
    std::cout << "    - Deref vtable: 1-2 cycles\n";
    std::cout << "    - Load func ptr: 1-2 cycles\n";
    std::cout << "    - Indirect jump: 1-2 cycles\n";
    std::cout << "    - Pipeline flush: 1-2 cycles\n\n";
    
    std::cout << "BRANCH PREDICTION IMPACT:\n";
    std::cout << "  Non-virtual: CPU predicts correctly (0 penalty)\n";
    std::cout << "  Virtual: CPU can't predict (10-20 cycle misprediction!)\n\n";
    
    std::cout << "INLINING IMPACT:\n";
    std::cout << "  Non-virtual: compiler inlines aggressively\n";
    std::cout << "  Virtual: NEVER inlined (resolved at runtime)\n";
    std::cout << "  Lost optimization = 2-10% slowdown in hot paths\n\n";
    
    std::cout << "HFT IMPLICATION:\n";
    std::cout << "  1000 packet handlers x 100K packets/sec\n";
    std::cout << "  = 100M virtual calls/sec\n";
    std::cout << "  = 5-10 extra cycles per call\n";
    std::cout << "  = 500M-1B extra CPU cycles/sec\n";
    std::cout << "  = UNACCEPTABLE for sub-microsecond latency!\n\n";
}

// ============================================================================
// PART 3: CRTP - CURIOUSLY RECURRING TEMPLATE PATTERN
// ============================================================================

/*
 * CRTP = Static Polymorphism Alternative to Virtual Functions
 * 
 * IDEA:
 * Base class is templated on derived class.
 * Derived class inherits from Base<Derived>.
 * Base class casts `this` to Derived* and calls methods.
 * 
 * MECHANISM (pseudocode):
 * template<typename Derived> class Base {
 *   void interface() {
 *     static_cast<Derived*>(this)->implementation();
 *   }
 * };
 * class Derived : public Base<Derived> {
 *   void implementation() { }
 * };
 * 
 * COMPILE-TIME DISPATCH:
 * Compiler KNOWS the exact type at compile time.
 * Can inline the entire call chain.
 * Zero runtime overhead.
 * 
 * WHY "CURIOUSLY RECURRING"?
 * Odd pattern: Derived passes itself to Base.
 * Self-referential template instantiation.
 * First confuses everyone, then becomes elegant.
 */

template<typename Derived>
class CRTPPacketHandler {
public:
    // Non-virtual interface (NVI pattern)
    void handle(const unsigned char* data, size_t len) {
        // Dispatch to derived class at COMPILE TIME
        static_cast<Derived*>(this)->handle_impl(data, len);
    }
};

class CRTPMarketDataHandler : public CRTPPacketHandler<CRTPMarketDataHandler> {
public:
    void handle_impl(const unsigned char* data, size_t len) {
        std::cout << "CRTP: Handling market data (" << len << " bytes)\n";
    }
};

class CRTPOrderHandler : public CRTPPacketHandler<CRTPOrderHandler> {
public:
    void handle_impl(const unsigned char* data, size_t len) {
        std::cout << "CRTP: Handling order (" << len << " bytes)\n";
    }
};

void demo_crtp() {
    std::cout << "=== CRTP: STATIC POLYMORPHISM ===\n\n";
    
    std::cout << "Dynamic Polymorphism (virtual):\n";
    std::vector<std::unique_ptr<PacketHandler>> dynamic;
    dynamic.push_back(std::make_unique<MarketDataHandler>());
    dynamic.push_back(std::make_unique<OrderHandler>());
    
    unsigned char data[10] = {0};
    for (auto& h : dynamic) {
        h->handle_packet(data, 10);  // vtable lookup
    }
    std::cout << "Cost: vtable lookup + indirect jump per call\n";
    std::cout << "Can't inline\n";
    std::cout << "Heterogeneous container (different types)\n\n";
    
    std::cout << "Static Polymorphism (CRTP):\n";
    CRTPMarketDataHandler md;
    CRTPOrderHandler od;
    
    md.handle(data, 10);  // Direct call, can inline
    od.handle(data, 10);  // Direct call, can inline
    std::cout << "Cost: ZERO (inlined at compile time)\n";
    std::cout << "Can inline aggressively\n";
    std::cout << "Compiler knows exact type\n";
    std::cout << "Problem: Can't use heterogeneous containers easily\n\n";
}

// ============================================================================
// PART 4: CRTP TRADEOFFS
// ============================================================================

/*
 * ADVANTAGES:
 * + ZERO runtime overhead (fully inlined)
 * + Compiler knows type, can optimize heavily
 * + No vtable memory overhead
 * + No branch misprediction penalty
 * + Better cache locality (no vtable indirection)
 * 
 * DISADVANTAGES:
 * - Can't store in heterogeneous containers easily
 *   (Can't have std::vector<CRTPHandler*> with mixed types)
 * - Type information lost at runtime
 * - Larger code size (templates generate code per type)
 * - Compile-time polymorphism only
 * - Harder to use for plugin systems
 * - Derived class must know about Base template parameter
 * 
 * WHEN TO USE:
 * - Performance-critical code (HFT, real-time)
 * - Known types at compile time
 * - Hot path optimization
 * - When you DON'T need heterogeneous containers
 * 
 * WHEN NOT TO USE:
 * - Plugin architectures (types unknown at compile time)
 * - Heterogeneous collections needed
 * - Quick prototyping (vtables are simpler)
 * - When code size matters (templates bloat binary)
 */

void explain_crtp_tradeoffs() {
    std::cout << "=== CRTP TRADEOFFS ===\n\n";
    
    std::cout << "ADVANTAGES (CRTP):\n";
    std::cout << "  + Zero runtime overhead\n";
    std::cout << "  + Fully inlined\n";
    std::cout << "  + No vtable memory\n";
    std::cout << "  + No branch misprediction\n";
    std::cout << "  + Better cache locality\n";
    std::cout << "  + Compiler optimizes aggressively\n\n";
    
    std::cout << "DISADVANTAGES (CRTP):\n";
    std::cout << "  - Can't use heterogeneous containers\n";
    std::cout << "  - Type known only at compile time\n";
    std::cout << "  - Larger code size (template instantiation)\n";
    std::cout << "  - Not suitable for plugin systems\n";
    std::cout << "  - Harder to debug\n";
    std::cout << "  - Learning curve\n\n";
    
    std::cout << "WHEN TO USE CRTP:\n";
    std::cout << "  - HFT systems (latency-critical)\n";
    std::cout << "  - Real-time systems\n";
    std::cout << "  - Tight loops\n";
    std::cout << "  - When types known at compile time\n\n";
    
    std::cout << "WHEN TO USE VIRTUAL:\n";
    std::cout << "  - Plugin systems\n";
    std::cout << "  - Heterogeneous containers needed\n";
    std::cout << "  - Runtime type discovery\n";
    std::cout << "  - Prototyping\n\n";
}

// ============================================================================
// PART 5: TRADING SYSTEMS CONCEPTS - TRIVIALLY COPYABLE PACKETS
// ============================================================================

/*
 * CORE REQUIREMENT FOR HFT:
 * "Can be copied quickly with raw memory operations (memcpy)"
 * 
 * This requires: IS_TRIVIALLY_COPYABLE<T> == true
 * 
 * TRIVIALLY COPYABLE DEFINITION:
 * - No user-defined copy constructor
 * - No user-defined move constructor
 * - No user-defined copy assignment operator
 * - No user-defined move assignment operator
 * - No user-defined destructor
 * - All members are trivially copyable
 * - Can be copied with memcpy/memmove
 * 
 * WHY MATTERS FOR TRADING:
 * - Packet parsing: read from network buffer, interpret as struct
 * - Ring buffers: copy packets with memcpy (0.1% overhead)
 * - Hardware acceleration: DMA requires trivially copyable
 * - Lock-free queues: atomic operations on trivial types
 * 
 * EXAMPLE PACKET STRUCTURE:
 */

// GOOD: Trivially copyable market data packet
struct MarketDataPacket {
    uint64_t timestamp;          // nanoseconds since epoch
    uint32_t sequence_number;    // monotonic counter
    uint16_t symbol_id;          // index into symbol table
    uint16_t reserved;           // padding for alignment
    double bid_price;
    double ask_price;
    uint32_t bid_size;
    uint32_t ask_size;
};

// Verify it's trivially copyable
static_assert(std::is_trivially_copyable_v<MarketDataPacket>,
              "MarketDataPacket must be trivially copyable!");

// BAD: NOT trivially copyable (string has destructor)
struct BadPacket {
    uint64_t timestamp;
    std::string symbol;  // Has non-trivial destructor!
    double price;
};

// Static check catches this at compile time
static_assert(!std::is_trivially_copyable_v<BadPacket>,
              "BadPacket is not trivially copyable");

// ============================================================================
// PART 6: CHECKING FOR PACKET FIELDS (HAS_SEQUENCE_NUMBER)
// ============================================================================

/*
 * CONCEPT: Check if packet struct contains sequence number field
 * Useful for building generic packet handlers.
 * 
 * Use case: Write handlers that work with any packet that has sequence number
 * without needing to know the exact struct type.
 */

// Type trait to detect if type has sequence_number field
template<typename T>
class HasSequenceNumber {
private:
    // SFINAE: tries to access sequence_number, fails gracefully if not present
    template<typename U>
    static auto test(U* p) -> decltype((void)p->sequence_number, std::true_type{});
    
    template<typename>
    static std::false_type test(...);
    
public:
    static constexpr bool value = decltype(test<T>(nullptr))::value;
};

// Helper
template<typename T>
inline constexpr bool has_sequence_number_v = HasSequenceNumber<T>::value;

// Test it
void demo_packet_concepts() {
    std::cout << "=== TRADING PACKET DESIGN CONCEPTS ===\n\n";
    
    std::cout << "TRIVIALLY COPYABLE TEST:\n";
    std::cout << "  MarketDataPacket trivially copyable? " 
              << std::boolalpha << std::is_trivially_copyable_v<MarketDataPacket>
              << "\n";
    std::cout << "  BadPacket trivially copyable? " 
              << std::is_trivially_copyable_v<BadPacket>
              << "\n\n";
    
    std::cout << "SEQUENCE NUMBER DETECTION:\n";
    std::cout << "  MarketDataPacket has sequence_number? " 
              << has_sequence_number_v<MarketDataPacket>
              << "\n";
    
    // Test with a packet that lacks sequence_number
    struct SimplePacket {
        uint64_t timestamp;
        double price;
    };
    std::cout << "  SimplePacket has sequence_number? " 
              << has_sequence_number_v<SimplePacket>
              << "\n\n";
    
    std::cout << "LAYOUT CHECK:\n";
    std::cout << "  MarketDataPacket size: " << sizeof(MarketDataPacket) << " bytes\n";
    std::cout << "  Alignment: " << alignof(MarketDataPacket) << " bytes\n";
    std::cout << "  offsetof(sequence_number): " 
              << offsetof(MarketDataPacket, sequence_number) << "\n\n";
    
    // Actual packet
    MarketDataPacket pkt;
    pkt.timestamp = 1234567890;
    pkt.sequence_number = 42;
    pkt.symbol_id = 100;
    pkt.bid_price = 99.50;
    pkt.ask_price = 99.51;
    
    std::cout << "PACKET INSTANCE:\n";
    std::cout << "  Timestamp: " << pkt.timestamp << "\n";
    std::cout << "  Sequence: " << pkt.sequence_number << "\n";
    std::cout << "  Bid: " << pkt.bid_price << " / Ask: " << pkt.ask_price << "\n\n";
    
    // Memcpy test
    MarketDataPacket pkt_copy;
    std::memcpy(&pkt_copy, &pkt, sizeof(MarketDataPacket));
    std::cout << "MEMCPY TEST:\n";
    std::cout << "  Original sequence: " << pkt.sequence_number << "\n";
    std::cout << "  Copied sequence: " << pkt_copy.sequence_number << "\n";
    std::cout << "  Success: " << (pkt_copy.sequence_number == pkt.sequence_number) << "\n\n";
}

// ============================================================================
// PART 7: TYPE TRAITS FOR TRADING SYSTEMS
// ============================================================================

/*
 * USEFUL TRAITS FOR HFT:
 * 
 * std::is_trivially_copyable<T>
 *   - Can use memcpy (critical for HFT)
 * 
 * std::is_aggregate<T>
 *   - Can aggregate-initialize (brace init)
 * 
 * std::is_pod<T> (deprecated in C++20)
 *   - Plain Old Data, safest for serialization
 * 
 * std::is_standard_layout<T>
 *   - Layout is same as C (safe for binary protocols)
 * 
 * Custom: has_sequence_number, has_timestamp, has_price
 *   - Packet type detection
 * 
 * std::has_virtual_destructor<T>
 *   - Check if safe to cast pointers
 * 
 * std::underlying_type<T>
 *   - Get base type of enum (useful for packet types)
 */

void demo_type_traits_for_trading() {
    std::cout << "=== TYPE TRAITS FOR TRADING SYSTEMS ===\n\n";
    
    std::cout << "MarketDataPacket traits:\n";
    std::cout << "  is_trivially_copyable: " 
              << std::boolalpha << std::is_trivially_copyable_v<MarketDataPacket> << "\n";
    std::cout << "  is_aggregate: " 
              << std::is_aggregate_v<MarketDataPacket> << "\n";
    std::cout << "  is_standard_layout: " 
              << std::is_standard_layout_v<MarketDataPacket> << "\n";
    std::cout << "  has_virtual_destructor: " 
              << std::has_virtual_destructor_v<MarketDataPacket> << "\n";
    std::cout << "  is_default_constructible: " 
              << std::is_default_constructible_v<MarketDataPacket> << "\n\n";
    
    std::cout << "Usage in trading system:\n";
    std::cout << "  - Can memcpy? " << std::is_trivially_copyable_v<MarketDataPacket> 
              << " -> can use DMA, ring buffers\n";
    std::cout << "  - Can binary-serialize? " << std::is_standard_layout_v<MarketDataPacket>
              << " -> safe for wire protocol\n";
    std::cout << "  - Can aggregate-init? " << std::is_aggregate_v<MarketDataPacket>
              << " -> MarketDataPacket p{ts, seq, sym, ...};\n\n";
}

// ============================================================================
// MAIN
// ============================================================================

int main() {
    std::cout << "\n";
    std::cout << "╔════════════════════════════════════════════════════════════╗\n";
    std::cout << "║ POLYMORPHISM, CRTP & TRADING SYSTEMS DESIGN              ║\n";
    std::cout << "╚════════════════════════════════════════════════════════════╝\n\n";
    
    demo_polymorphism_types();
    explain_virtual_overhead();
    demo_crtp();
    explain_crtp_tradeoffs();
    demo_packet_concepts();
    demo_type_traits_for_trading();
    
    std::cout << "╔════════════════════════════════════════════════════════════╗\n";
    std::cout << "║ SUMMARY                                                    ║\n";
    std::cout << "╚════════════════════════════════════════════════════════════╝\n\n";
    
    std::cout << "POLYMORPHISM:\n";
    std::cout << "  Static: templates, overloading (compile-time, 0 cost)\n";
    std::cout << "  Dynamic: virtual functions (runtime, 5-10 cycles/call)\n\n";
    
    std::cout << "VIRTUAL FUNCTION OVERHEAD:\n";
    std::cout << "  Memory: +8 bytes per object\n";
    std::cout << "  CPU: 5-10 cycles per call\n";
    std::cout << "  Branch misprediction: 10-20 cycles\n";
    std::cout << "  No inlining possible\n";
    std::cout << "  UNACCEPTABLE for HFT\n\n";
    
    std::cout << "CRTP SOLUTION:\n";
    std::cout << "  Static dispatch at compile time\n";
    std::cout << "  Zero runtime overhead\n";
    std::cout << "  Fully inlined\n";
    std::cout << "  But: no heterogeneous containers\n\n";
    
    std::cout << "TRADING SYSTEMS DESIGN:\n";
    std::cout << "  Packets must be trivially copyable\n";
    std::cout << "  Enables memcpy, DMA, lock-free queues\n";
    std::cout << "  Use type traits to detect packet fields\n";
    std::cout << "  Use CRTP for packet handlers (no virtual)\n";
    std::cout << "  Avoid virtual functions in hot paths\n\n";
    
    return 0;
}

/*
 * KEY TAKEAWAYS FOR TRADING SYSTEMS:
 * 
 * 1. NEVER use virtual functions in packet handlers
 *    -> Use CRTP instead
 *    -> 5-10 cycle savings per packet
 *    -> = millions of cycles on 100K packets/sec
 * 
 * 2. ALL packet structs MUST be trivially copyable
 *    -> Static assert it
 *    -> No std::string, std::vector, smart pointers
 *    -> Only POD types (uint64_t, double, etc)
 * 
 * 3. Detect packet fields with type traits
 *    -> Build generic handlers
 *    -> Don't assume struct layout
 * 
 * 4. Use is_standard_layout for binary protocols
 *    -> Guarantees no padding surprises
 *    -> Safe for binary serialization
 * 
 * 5. Profile before optimizing
 *    -> But CRTP is almost always right for HFT
 *    -> Virtual functions are almost always wrong
 */
