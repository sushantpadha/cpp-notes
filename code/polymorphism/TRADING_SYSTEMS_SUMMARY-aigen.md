# Complete Trading Systems Design Reference

## Files in This Suite

### 1. **polymorphism_crtp_trading.cpp** (~450 lines)

**What it covers:**
- Polymorphism fundamentals (static vs dynamic)
- Virtual function performance overhead breakdown
- CRTP pattern with working examples
- Dynamic vs static polymorphism comparison
- Trivially copyable packet structures
- Type traits for packet field detection
- Trading systems design patterns

**Key sections:**
- PART 1: Static vs Dynamic polymorphism
- PART 2: Virtual function overhead analysis
- PART 3: CRTP mechanism and usage
- PART 4: CRTP tradeoffs
- PART 5: Trivially copyable packets (real NASDAQ-like structs)
- PART 6: Field detection with type traits
- PART 7: Type traits for trading systems

**Run:** `g++ -std=c++20 polymorphism_crtp_trading.cpp && ./a.out`

---

### 2. **advanced_trading_crtp.cpp** (~500 lines)

**What it covers:**
- Real exchange feed packet structures (Nasdaq-like)
- Protocol design (SystemEvent, StockDirectory, TradeReport, Quote)
- CRTP packet handler framework
- Dispatch routing (type-based)
- Field detection demonstration
- Binary layout verification
- Performance simulation

**Key sections:**
- PART 1: Exchange feed packet structs
- PART 2: Type traits for field detection
- PART 3: CRTP packet handler base class
- PART 4: Concrete handler implementations
- PART 5: Dispatch router with zero overhead
- PART 6: Field detection demo
- PART 7: Binary layout analysis

**Run:** `g++ -std=c++20 -O2 advanced_trading_crtp.cpp && ./a.out`

**Output includes:**
- Binary layouts of all packet types
- Field detection for each packet
- Simulated market feed parsing
- Handler statistics

---

### 3. **POLYMORPHISM_CRTP_GUIDE-aigen.md** (Complete guide)

**What it covers:**
- Polymorphism definition and two types
- Static polymorphism (compile-time)
- Dynamic polymorphism (runtime)
- Virtual function overhead details
- CRTP pattern explained
- CRTP vs virtual functions table
- Trading systems core concepts
- Trivially copyable definition and requirements
- Field detection with SFINAE
- Type traits for trading systems
- Real-world example architecture
- Design checklist
- When to use what

**Sections:**
1. What is polymorphism?
2. Virtual function performance overhead
3. CRTP - Curiously Recurring Template Pattern
4. CRTP vs Virtual Functions
5. Trading systems design - core concepts
6. Detecting packet fields with type traits
7. Type traits for trading systems
8. Real-world example - NASDAQ-like parser
9. Design checklist
10. When to use what

---

## Quick Reference: Your Questions Answered

### Q1: What is polymorphism? Static or dynamic?

**Answer:** Polymorphism = "many forms" (ability to operate on objects of different types)

**Static (compile-time):**
- Function/operator overloading
- Templates
- CRTP
- Zero runtime cost

**Dynamic (runtime):**
- Virtual functions
- 5-10 cycles per call
- More common in legacy code

**Most modern performance-critical code uses static polymorphism.**

### Q2: Performance considerations of dynamic polymorphism?

**Memory cost:** +8 bytes per object (vptr)

**CPU cost per call:** 5-10 cycles (vtable lookup + indirect jump)

**Branch prediction:** 10-20 cycle misprediction penalty

**Inlining:** Never inlined (resolved at runtime)

**For HFT:** 100M virtual calls/sec × 5-10 cycles = 500M-1B extra CPU cycles/sec = **UNACCEPTABLE**

### Q3: What is CRTP? Example of dynamic vs static?

**CRTP = Curiously Recurring Template Pattern**

Base class templated on derived class:
```cpp
template<typename Derived>
class Base {
    void interface() {
        static_cast<Derived*>(this)->implementation();
    }
};

class Derived : public Base<Derived> {
    void implementation() { /* ... */ }
};
```

**Dynamic example (see file):**
```cpp
std::vector<std::unique_ptr<PacketHandler>> handlers;
for (auto& h : handlers) {
    h->handle_packet(data, len);  // Virtual dispatch
}
```

**Static example (see file):**
```cpp
CRTPMarketDataHandler md;
CRTPOrderHandler od;
md.handle(data, len);  // Direct call, inlined
od.handle(data, len);  // Direct call, inlined
```

### Q4: CRTP tradeoffs?

**Advantages:**
- Zero runtime overhead (fully inlined)
- No vtable memory
- No branch misprediction
- Better cache locality
- Compiler optimizes aggressively

**Disadvantages:**
- Can't use heterogeneous containers
- Type must be known at compile time
- Larger code size (template instantiation)
- Not suitable for plugin systems
- Learning curve

**Best for:** HFT, real-time systems, when types known at compile time

### Q5: Concepts for trading systems?

#### Can be copied with memcpy?
→ **std::is_trivially_copyable<T>**
- No user-defined destructors
- No virtual functions
- All members trivial
- Only POD types (uint64_t, double, etc.)

#### Check for sequence_number field?
→ **Type trait with SFINAE**
```cpp
template<typename T>
class HasSequenceNumber {
    template<typename U>
    static auto test(U* p) -> decltype((void)p->sequence_number, std::true_type{});
    template<typename> static std::false_type test(...);
};
```

#### Other useful traits?
- `is_standard_layout` - binary serialization safe
- `is_aggregate` - brace-initialization
- `has_timestamp` - for latency measurement
- `has_symbol_id` - for symbol lookup
- `has_price_data` - for quote packets

---

## Architecture Overview

```
Network Packet (raw bytes)
        ↓
     [memcpy to struct]
        ↓
   PacketRouter
        ↓
   [switch on type]
        ↓
    ┌───┴───┬───────┬──────────┐
    ↓       ↓       ↓          ↓
SystemEvent StockDir Trade   Quote
Handler    Handler   Handler Handler
(CRTP)     (CRTP)   (CRTP)  (CRTP)
    ↓       ↓       ↓         ↓
    └───┬───┴───────┴─────────┘
        ↓
Order Book / Symbol Table / Matching Engine
```

**Key characteristics:**
- No virtual functions (all CRTP)
- All packets trivially copyable
- Type traits for field detection
- Switch-based dispatch (compiler optimizes)
- Statistics per handler
- <1 microsecond per-packet latency

---

## Packet Design Checklist

```cpp
struct MyPacket {
    // Required fields
    uint64_t timestamp;         // Nanosecond precision
    uint32_t sequence_number;   // Monotonic counter
    
    // Type-specific fields
    uint16_t symbol_id;         // Symbol lookup
    double bid_price, ask_price; // Quote updates
    
    // Padding for alignment
    uint16_t reserved;
};

// Compile-time validation
static_assert(std::is_trivially_copyable_v<MyPacket>);
static_assert(std::is_standard_layout_v<MyPacket>);
static_assert(sizeof(MyPacket) % 8 == 0);  // Cache-aligned
```

### ❌ Don't Do This

```cpp
struct BadPacket {
    uint64_t timestamp;
    std::string symbol;        // ❌ Has destructor!
    double price;
    std::vector<int> data;     // ❌ Has destructor!
};
```

### ✅ Do This Instead

```cpp
struct GoodPacket {
    uint64_t timestamp;
    uint16_t symbol_id;        // ✅ Index into table
    double price;
    uint32_t data_len;         // ✅ Length, data is separate
};
```

---

## Performance Numbers

### Virtual Function Call Cost

```
Non-virtual: 1-2 cycles (can inline)
Virtual: 5-10 cycles
  - Load vptr: 1-2 cycles
  - Deref vtable: 1-2 cycles
  - Load func ptr: 1-2 cycles
  - Indirect jump: 1-2 cycles
  - Pipeline flush: 1-2 cycles

Branch misprediction: +10-20 cycles
```

### HFT Scenario

```
1000 handlers × 100K packets/sec
= 100M virtual calls/sec
= 500M-1B extra CPU cycles/sec
= ~1% of CPU time per microsecond of latency
= UNACCEPTABLE for <1 microsecond latency target
```

### CRTP Solution

```
Same 100M calls/sec
= 0 cycles overhead (inlined)
= 0 memory overhead
= 0 branch misprediction
= <1 microsecond latency achievable
```

---

## Comparison Table

| Aspect | Virtual | CRTP | Templates |
|--------|---------|------|-----------|
| Dispatch time | Runtime | Compile-time | Compile-time |
| Overhead per call | 5-10 cycles | 0 cycles | 0 cycles |
| Memory per object | +8 bytes | 0 bytes | 0 bytes |
| Heterogeneous containers | ✅ Yes | ❌ No | ❌ No |
| Runtime type discovery | ✅ Yes | ❌ No | ❌ No |
| Inlining | ❌ Never | ✅ Always | ✅ Always |
| Plugin systems | ✅ Yes | ❌ No | ❌ No |
| HFT suitability | ❌ No | ✅ Yes | ✅ Yes |
| Code size | Small | Large | Large |
| Complexity | Low | High | High |

---

## When to Use

### Use Virtual When:
- Need plugin system (runtime discovery)
- Need heterogeneous containers
- Not in performance-critical path
- Prototyping/rapid development

### Use CRTP When:
- HFT, real-time systems
- Types known at compile time
- Performance critical
- Need to eliminate 5-10 cycle overhead
- Large-scale packet processing

### Use Templates When:
- Generic containers (std::vector<T>)
- Generic algorithms (std::sort)
- Type-safe abstraction
- Code reuse across types

---

## Testing Your Designs

### Verify Packets Are Safe

```cpp
// Compile-time checks
static_assert(std::is_trivially_copyable_v<MyPacket>);
static_assert(std::is_standard_layout_v<MyPacket>);
static_assert(sizeof(MyPacket) % 8 == 0);

// Runtime checks
MyPacket original{...};
MyPacket copy;
std::memcpy(&copy, &original, sizeof(MyPacket));
assert(copy.sequence_number == original.sequence_number);
```

### Verify Field Detection

```cpp
static_assert(has_sequence_number_v<MyPacket>);
static_assert(has_timestamp_v<MyPacket>);
static_assert(has_symbol_id_v<MyPacket>);
static_assert(has_price_data_v<MyPacket>);
```

### Measure Latency

```cpp
auto start = std::chrono::high_resolution_clock::now();
handler.process(packet_data, packet_len);
auto end = std::chrono::high_resolution_clock::now();
auto latency = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
```

---

## Production Considerations

### Alignment
- Packets should be 16-byte aligned for cache efficiency
- Use `alignas(16)` if needed

### Byte Order
- NASDAQ uses network byte order (big-endian)
- Use `htonll`, `ntohll` for conversion if needed

### Timing
- Timestamp field in nanoseconds
- Synchronized across all feeds
- Used for latency measurement and matching

### Sequence Numbers
- Each feed has independent sequence counter
- Monitor for gaps (lost packets)
- Gaps trigger retransmission request

### Symbol Table
- Build from StockDirectoryPacket
- symbol_id maps to canonical name
- Fast bidirectional lookup needed

### Order Book
- Updated by QuoteUpdatePacket
- Matching engine consumes TradeReportPacket
- State machine: Directory → Quotes → Trades

---

## References

- cppreference.com (virtual functions, type traits, trivially_copyable)
- Medium articles on polymorphism and CRTP
- Feabhas: Using final to improve performance
- TheLinuxCode: memcpy in modern C++
- UBOS: Devirtualization and static polymorphism

---

## Summary

**Start here if learning:**
1. Read POLYMORPHISM_CRTP_GUIDE-aigen.md (theory)
2. Run polymorphism_crtp_trading.cpp (see it work)
3. Read advanced_trading_crtp.cpp (real-world design)

**Use for reference:**
- POLYMORPHISM_CRTP_GUIDE-aigen.md → Theory and concepts
- polymorphism_crtp_trading.cpp → Basic examples
- advanced_trading_crtp.cpp → Real trading system design

**Key takeaway:** For HFT systems, CRTP + trivially copyable packets + type traits = sub-microsecond latency. Virtual functions = unacceptable performance overhead.
