# Polymorphism, CRTP & Trading Systems Design Guide

## Overview

This guide covers:
1. **Polymorphism fundamentals** - static vs dynamic
2. **Virtual function performance** - why they're too slow for HFT
3. **CRTP design pattern** - compile-time dispatch alternative
4. **Trading systems concepts** - trivially copyable packets, field detection
5. **Real-world example** - NASDAQ-like feed parser

---

## Part 1: What is Polymorphism?

**Polymorphism = "many forms"**

The ability of code to operate on objects of different types while maintaining correctness.

### Two Types

#### 1. Static Polymorphism (Compile-Time)

**Resolved at compile time. Zero runtime cost.**

Examples:
- Function overloading
- Operator overloading
- Templates
- CRTP (Curiously Recurring Template Pattern)

```cpp
void process(int x);      // Different code generated
void process(double x);   // for each type
void process(const char* x);
```

Each call is resolved at compile time. Compiler generates different code for each type.

#### 2. Dynamic Polymorphism (Runtime)

**Resolved at runtime. 5-10 CPU cycles per call.**

Examples:
- Virtual functions + inheritance
- Any use of `virtual` keyword

```cpp
class Handler {
    virtual void process(const Data& d) = 0;
};

class MarketDataHandler : public Handler {
    void process(const Data& d) override { /* ... */ }
};

// At runtime:
std::vector<std::unique_ptr<Handler>> handlers;
for (auto& h : handlers) {
    h->process(data);  // Lookup vptr, deref vtable, indirect jump
}
```

Exact function called is determined at runtime based on object's actual type.

### Which is More Common?

**Most modern performance-critical code uses STATIC polymorphism.**

- Legacy OOP: dynamic (virtual functions)
- Modern C++: static (templates, CRTP)
- Well-designed systems: both, used strategically

---

## Part 2: Virtual Function Performance Overhead

### Memory Cost

```
Each object with virtual function: +8 bytes (vptr)
1 million objects: 8 MB just for virtual pointers
```

### CPU Cycle Cost Per Call

Non-virtual function call: 1-2 CPU cycles (can be inlined)
Virtual function call: 5-10 cycles (vtable lookup + indirect jump)

Breakdown of virtual call:
```
1. Load vptr from object: 1-2 cycles
2. Dereference to vtable: 1-2 cycles
3. Load function pointer from vtable: 1-2 cycles
4. Indirect jump to function: 1-2 cycles
5. CPU pipeline flush: 1-2 cycles
Total: 5-10 cycles per call
```

### Branch Prediction Impact

- Non-virtual: CPU predicts correctly (0 penalty)
- Virtual: CPU can't predict which function (10-20 cycle misprediction penalty)

### Inlining Impact

- Non-virtual: compiler inlines aggressively (huge optimization)
- Virtual: NEVER inlined (resolved at runtime)
- Lost inlining = 2-10% slowdown in hot paths

### HFT Implication

```
1000 packet handlers x 100K packets/sec
= 100M virtual calls/sec
= 5-10 extra cycles per call
= 500M-1B extra CPU cycles/sec
= COMPLETELY UNACCEPTABLE for sub-microsecond latency!
```

### When It Hurts Most

1. **Tight loops** - millions of virtual calls per second
2. **Latency-sensitive** - HFT, real-time systems
3. **Cache misses** - vtable lookups cause cache misses
4. **Branch misprediction** - CPU can't predict which function

### When It's OK

1. **Setup code** - not in hot loops
2. **Plugin systems** - dynamic discovery needed anyway
3. **Heterogeneous collections** - need runtime polymorphism
4. **Prototyping** - simplicity > performance

---

## Part 3: CRTP - Curiously Recurring Template Pattern

### The Problem with Virtual Functions

You want polymorphic behavior but virtual functions are too slow.

### The CRTP Solution

CRTP is a design pattern where a base class is templated on a derived class, enabling compile-time polymorphism without virtual function overhead.

### How It Works

```cpp
// PSEUDOCODE (see actual .cpp files for working code)

template<typename Derived>
class Base {
public:
    void interface() {
        // Static cast to derived, call method at COMPILE TIME
        static_cast<Derived*>(this)->implementation();
    }
};

class Derived : public Base<Derived> {
public:
    void implementation() {
        // Derived-specific logic
    }
};
```

### Why "Curiously Recurring"?

The pattern is self-referential:
- Derived class inherits from Base<Derived>
- Base class knows about Derived at compile time
- Creates a strong, template-based relationship
- First confuses everyone, then becomes elegant

### Dispatch Mechanism

**Compiler fully specializes the template at compile time.**

```
Base<MarketDataHandler> -> generates one copy with Derived=MarketDataHandler
Base<OrderHandler> -> generates another copy with Derived=OrderHandler

Each copy inlines the dispatch completely.
Zero runtime overhead.
```

### Key Advantage: Full Inlining

```cpp
// Non-virtual:
handler->process(data);  // Direct call, INLINES

// Virtual:
handler->process(data);  // vptr lookup, vtable deref, indirect jump, NO INLINE
```

Compiler can inline the entire call chain in CRTP, but NOT virtual.

---

## Part 4: CRTP vs Virtual Functions - Side by Side

### Dynamic Polymorphism (Virtual)

**Pros:**
- Can store different types in heterogeneous container
- Runtime type discovery
- Easy for plugin systems
- Simpler to understand (traditional OOP)

**Cons:**
- 5-10 cycles per call overhead
- 10-20 cycle branch misprediction
- No inlining possible
- 8 bytes memory overhead per object
- Not suitable for HFT

### Static Polymorphism (CRTP)

**Pros:**
- Zero runtime overhead (fully inlined)
- Compiler optimizes aggressively
- No vtable memory overhead
- No branch misprediction
- Better cache locality
- Perfect for HFT and real-time

**Cons:**
- Can't store mixed types in single container
- Type must be known at compile time
- Larger code size (template instantiation)
- Not suitable for plugin systems
- Learning curve (less familiar pattern)

### Performance Summary

| Operation | Virtual | CRTP |
|-----------|---------|------|
| Per-call overhead | 5-10 cycles | 0 cycles |
| Branch misprediction | 10-20 cycles | 0 cycles |
| Inlining | Never | Always |
| Memory per object | +8 bytes | 0 bytes |
| HFT suitability | ❌ No | ✅ Yes |

---

## Part 5: Trading Systems Design - Core Concepts

### Requirement 1: Trivially Copyable Packets

A trivially copyable type is a type whose storage is contiguous and can be copied with memcpy, for scalar types, trivially copyable classes and arrays.

**Why?** For raw buffers, network packets, file IO, compression, and tight loops over trivially copyable data, memcpy is safe and efficient.

**For HFT:**
- Network packets arrive as raw bytes
- Need to interpret as structs (cast pointer)
- memcpy performance is critical
- Ring buffers, DMA, lock-free queues all require trivially copyable

### Requirements for Trivially Copyable

A class is trivially copyable if:
1. Uses implicitly defined copy/move constructors
2. Uses implicitly defined copy/move assignment
3. Uses implicitly defined destructor
4. All members are trivially copyable
5. No custom user-provided special member functions

### What Breaks Trivially Copyable

❌ User-defined destructor
❌ User-defined copy constructor
❌ User-defined move constructor
❌ std::string (has destructor)
❌ std::vector (has destructor)
❌ Smart pointers (have destructors)
❌ Virtual functions (needs vtable)

### What Works

✅ Built-in types (uint64_t, double, int)
✅ Arrays of trivial types
✅ Structs with only trivial members
✅ Enums
✅ Raw pointers (dangerous but trivial)

### Example: Market Data Packet

```cpp
struct MarketDataPacket {
    uint64_t timestamp;        // Network time (nanoseconds)
    uint32_t sequence_number;  // Monotonic counter
    uint16_t symbol_id;        // Maps to symbol table
    uint16_t reserved;         // Padding for alignment
    double bid_price;          // Bid in dollars
    double ask_price;          // Ask in dollars
    uint32_t bid_size;         // Bid size
    uint32_t ask_size;         // Ask size
};

// Verify
static_assert(std::is_trivially_copyable_v<MarketDataPacket>);
static_assert(std::is_standard_layout_v<MarketDataPacket>);

// Usage
MarketDataPacket pkt;
std::memcpy(&pkt, network_buffer, sizeof(pkt));  // SAFE & FAST
```

---

## Part 6: Detecting Packet Fields with Type Traits

### Problem

Different packet types have different fields. How can you write a generic handler?

### Solution: SFINAE-based Field Detection

Use template SFINAE to detect if a type has a field:

```cpp
template<typename T>
class HasSequenceNumber {
private:
    // SFINAE: tries to access sequence_number
    template<typename U>
    static auto test(U* p) -> decltype((void)p->sequence_number, std::true_type{});
    
    // Fallback: if above fails
    template<typename> static std::false_type test(...);
    
public:
    // Result: true if test succeeded, false if fallback
    static constexpr bool value = decltype(test<T>(nullptr))::value;
};

// Usage
static_assert(has_sequence_number_v<MarketDataPacket>);  // true
static_assert(!has_sequence_number_v<SomeOtherType>);    // false
```

### Why This Matters for HFT

1. **Generic handlers** - write once, works for any packet with sequence_number
2. **Compile-time validation** - no runtime checks
3. **Type safety** - compiler proves field exists
4. **Zero overhead** - trait resolved at compile time

### Example: Compile-Time Field Check in Handler

```cpp
class TradeHandler : public PacketHandler<TradeHandler> {
    void handle_packet(const uint8_t* data, size_t len) {
        const auto* pkt = reinterpret_cast<const TradePacket*>(data);
        
        // Compile-time check: only process if has price field
        if constexpr (has_price_data_v<TradePacket>) {
            // This code only generated if TradePacket has prices
            double price = static_cast<double>(pkt->price) / 10000.0;
            process_trade(price);
        }
    }
};
```

---

## Part 7: Type Traits for Trading Systems

### Essential Traits

#### is_trivially_copyable
```cpp
std::is_trivially_copyable_v<T>
// true if can use memcpy
```

#### is_standard_layout
```cpp
std::is_standard_layout_v<T>
// true if C-compatible layout (safe for binary protocols)
```

#### is_aggregate
```cpp
std::is_aggregate_v<T>
// true if can brace-initialize: T t{a, b, c};
```

#### Custom: has_sequence_number
```cpp
has_sequence_number_v<T>
// true if T has sequence_number field (for gap detection)
```

#### Custom: has_timestamp
```cpp
has_timestamp_v<T>
// true if T has timestamp field (for latency measurement)
```

#### Custom: has_symbol_id
```cpp
has_symbol_id_v<T>
// true if T has symbol_id field (for symbol lookup)
```

#### Custom: has_price_data
```cpp
has_price_data_v<T>
// true if T has bid_price & ask_price fields
```

### Trading System Design Pattern

```cpp
struct MyPacket {
    uint64_t timestamp;        // ✅ Required for timing
    uint32_t sequence_number;  // ✅ Required for gap detection
    uint16_t symbol_id;        // ✅ Required for symbol lookup
    double bid_price, ask_price;  // Optional: for quote packets
};

// Compile-time checks
static_assert(std::is_trivially_copyable_v<MyPacket>);
static_assert(std::is_standard_layout_v<MyPacket>);
static_assert(has_timestamp_v<MyPacket>);
static_assert(has_sequence_number_v<MyPacket>);
static_assert(has_symbol_id_v<MyPacket>);
// If any fail: COMPILE ERROR, not runtime surprise
```

---

## Part 8: Real-World Example - NASDAQ-like Feed Parser

See `advanced_trading_crtp.cpp` for complete implementation.

### Architecture

```
Network Buffer
    ↓
PacketRouter (dispatcher)
    ↓
[switch on packet type]
    ├─→ SystemEventHandler (CRTP)
    ├─→ StockDirectoryHandler (CRTP)
    ├─→ TradeReportHandler (CRTP)
    └─→ QuoteUpdateHandler (CRTP)
    ↓
Order Book / Symbol Table / Matching Engine
```

### Key Characteristics

1. **All handlers use CRTP** - zero virtual function overhead
2. **All packets trivially copyable** - memcpy safe
3. **Field detection with type traits** - generic logic
4. **Dispatcher with switch statement** - compiler optimizes
5. **Statistics per handler** - track packet flow

### Performance Characteristics

- **Per-packet latency**: <1 microsecond (typical)
- **Virtual calls**: ZERO (all CRTP)
- **Memory overhead**: ZERO (no vtables)
- **Packet throughput**: 1M+ packets/second
- **Branch mispredictions**: Minimal (switch statement only)

---

## Part 9: Design Checklist for Trading Systems

### Packet Design
- [ ] All structs trivially copyable (static_assert)
- [ ] All structs standard_layout (binary serialization safe)
- [ ] All have timestamp field (nanosecond precision)
- [ ] All have sequence_number field (gap detection)
- [ ] Aligned to 8-byte boundaries (cache efficiency)
- [ ] No std::string, std::vector, smart pointers
- [ ] Only POD types (uint64_t, double, etc.)

### Handler Design
- [ ] Use CRTP, not virtual functions
- [ ] Each handler = dedicated instance
- [ ] Inline all hot paths
- [ ] Zero heap allocation in hot path
- [ ] Statistics tracking per handler
- [ ] Proper error handling (skip malformed packets)

### Type Trait Usage
- [ ] Detect required fields (timestamp, sequence_number)
- [ ] Detect optional fields (bid_price, ask_price)
- [ ] Compile-time validation of packets
- [ ] Generic handlers for similar packet types

### Testing
- [ ] Verify trivially copyable (runtime checks)
- [ ] Verify memcpy works correctly
- [ ] Check sequence gaps
- [ ] Measure per-packet latency
- [ ] Profile cache misses
- [ ] Test with real feed data

---

## Part 10: When to Use What

### Use Virtual Functions When:
- Need plugin system (types unknown at compile time)
- Need heterogeneous containers
- Runtime type discovery required
- Not in performance-critical path
- Prototyping/quick development

### Use CRTP When:
- Performance-critical code
- HFT, real-time systems
- Types known at compile time
- Tight loops
- Need to eliminate 5-10 cycle overhead
- Large-scale packet processing

### Use Templates When:
- Generic containers (std::vector<T>)
- Algorithms (std::sort, std::transform)
- Type-safe abstraction
- Code reuse across types

---

## Summary

1. **Polymorphism**: Many forms (static/dynamic)
2. **Static**: Compile-time, zero cost (templates, CRTP)
3. **Dynamic**: Runtime, 5-10 cycles per call (virtual)
4. **CRTP**: Template-based static polymorphism, compiles to direct calls
5. **Trading systems**: Trivially copyable packets + CRTP handlers + type traits
6. **Performance**: Sub-microsecond latency achievable with proper design

---

## References

- cppreference.com (std::is_trivially_copyable, virtual functions)
- Virtual functions and vtable mechanism (Medium)
- Using final to improve performance (Feabhas)
- Real-world trade-offs of dynamic polymorphism (Medium, 2026)
- Static polymorphism with CRTP (Dev Genius)
- Devirtualization and static polymorphism (UBOS)
- Dynamic vs static polymorphism comparison
- Trivially copyable definition (cplusplus.com)
- memcpy in modern C++ (TheLinuxCode)
- Trivially copyable requirements (cppreference)
