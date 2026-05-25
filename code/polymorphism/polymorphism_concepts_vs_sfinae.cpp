/*
 * TRADING SYSTEMS: C++20 CONCEPTS vs SFINAE TRAITS
 * 
 * Shows both approaches for detecting packet fields:
 * - SFINAE (traditional, complex but powerful)
 * - Concepts (C++20, clean and readable)
 * 
 * Both achieve the same goal: detect fields at compile time
 * But concepts are the modern, preferred way
 */

#include <iostream>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <iomanip>

// ============================================================================
// PART 1: PACKET STRUCTURES (Same as before)
// ============================================================================

enum class PacketType : uint8_t {
    SystemEvent = 'S',
    StockDirectory = 'R',
    TradeReport = 'T',
    QuoteUpdate = 'Q',
};

struct SystemEventPacket {
    uint64_t timestamp;
    uint32_t sequence_number;
    uint8_t event_code;
    uint8_t reserved1, reserved2, reserved3;
};

static_assert(std::is_trivially_copyable_v<SystemEventPacket>);

struct StockDirectoryPacket {
    uint64_t timestamp;
    uint32_t sequence_number;
    uint16_t symbol_id;
    uint8_t reserved1, reserved2;
    uint32_t market_cap_tier;
    uint8_t round_lot_size_flag;
    uint8_t reserved3, reserved4, reserved5;
};

static_assert(std::is_trivially_copyable_v<StockDirectoryPacket>);

struct TradeReportPacket {
    uint64_t timestamp;
    uint32_t sequence_number;
    uint16_t symbol_id;
    uint16_t reserved1;
    uint32_t shares;
    uint64_t price;
    uint64_t trade_id;
};

static_assert(std::is_trivially_copyable_v<TradeReportPacket>);

struct QuoteUpdatePacket {
    uint64_t timestamp;
    uint32_t sequence_number;
    uint16_t symbol_id;
    uint16_t reserved1;
    uint32_t bid_size;
    uint64_t bid_price;
    uint32_t ask_size;
    uint64_t ask_price;
};

static_assert(std::is_trivially_copyable_v<QuoteUpdatePacket>);

// ============================================================================
// PART 2: SFINAE TRAITS (The Old Way - Still Powerful)
// ============================================================================

/*
 * SFINAE = Substitution Failure Is Not An Error
 * 
 * How it works:
 * 1. Try to compile a template with a field access in return type
 * 2. If field doesn't exist: SFINAE rejects this overload
 * 3. Fall back to a default that returns false
 * 
 * Result: Compile-time check if field exists
 */

// Check if type has sequence_number field (SFINAE way)
template<typename T>
class HasSequenceNumberSFINAE {
private:
    // Try to access sequence_number in return type
    template<typename U>
    static auto test(U* p) -> decltype((void)p->sequence_number, std::true_type{});
    
    // Fallback: always matches
    template<typename>
    static std::false_type test(...);
    
public:
    static constexpr bool value = decltype(test<T>(nullptr))::value;
};

// Check if type has timestamp field (SFINAE way)
template<typename T>
class HasTimestampSFINAE {
private:
    template<typename U>
    static auto test(U* p) -> decltype((void)p->timestamp, std::true_type{});
    template<typename>
    static std::false_type test(...);
public:
    static constexpr bool value = decltype(test<T>(nullptr))::value;
};

// Check if type has symbol_id field (SFINAE way)
template<typename T>
class HasSymbolIdSFINAE {
private:
    template<typename U>
    static auto test(U* p) -> decltype((void)p->symbol_id, std::true_type{});
    template<typename>
    static std::false_type test(...);
public:
    static constexpr bool value = decltype(test<T>(nullptr))::value;
};

// Check if type has bid_price AND ask_price fields (SFINAE way)
template<typename T>
class HasPriceDataSFINAE {
private:
    template<typename U>
    static auto test(U* p) -> decltype((void)p->bid_price, (void)p->ask_price, std::true_type{});
    template<typename>
    static std::false_type test(...);
public:
    static constexpr bool value = decltype(test<T>(nullptr))::value;
};

// Helper variables
template<typename T> inline constexpr bool has_sequence_number_sfinae = HasSequenceNumberSFINAE<T>::value;
template<typename T> inline constexpr bool has_timestamp_sfinae = HasTimestampSFINAE<T>::value;
template<typename T> inline constexpr bool has_symbol_id_sfinae = HasSymbolIdSFINAE<T>::value;
template<typename T> inline constexpr bool has_price_data_sfinae = HasPriceDataSFINAE<T>::value;

// ============================================================================
// PART 3: C++20 CONCEPTS (The Modern Way - Much Cleaner!)
// ============================================================================

/*
 * CONCEPTS = Explicit compile-time constraints
 * 
 * How it works:
 * 1. Define requirements for types
 * 2. Compiler checks if type satisfies requirements
 * 3. If not, nice error message + compile failure
 * 
 * Why better than SFINAE:
 * - Much more readable
 * - Better error messages
 * - Can combine with requires clause
 * - Explicit intent (this is a constraint, not a hack)
 */

// Concept: Type must have sequence_number field
template<typename T>
concept HasSequenceNumber = requires(T t) {
    { t.sequence_number } -> std::convertible_to<uint32_t>;
};

// Concept: Type must have timestamp field
template<typename T>
concept HasTimestamp = requires(T t) {
    { t.timestamp } -> std::convertible_to<uint64_t>;
};

// Concept: Type must have symbol_id field
template<typename T>
concept HasSymbolId = requires(T t) {
    { t.symbol_id } -> std::convertible_to<uint16_t>;
};

// Concept: Type must have both bid_price and ask_price
template<typename T>
concept HasPriceData = requires(T t) {
    { t.bid_price } -> std::convertible_to<uint64_t>;
    { t.ask_price } -> std::convertible_to<uint64_t>;
};

// Combined concept: Must be a valid market data packet
template<typename T>
concept MarketDataPacket = 
    HasTimestamp<T> &&
    HasSequenceNumber<T> &&
    HasSymbolId<T>;

// ============================================================================
// PART 4: USING CONCEPTS IN TEMPLATES
// ============================================================================

/*
 * This is where concepts shine!
 * 
 * OLD WAY (SFINAE):
 *     template<typename T>
 *     typename std::enable_if<has_sequence_number_sfinae<T>, void>::type
 *     process(const T& packet) { ... }
 * 
 * NEW WAY (Concepts):
 *     template<HasSequenceNumber T>
 *     void process(const T& packet) { ... }
 * 
 * Much cleaner!
 */

// Process any packet that has sequence number
template<HasSequenceNumber T>
void check_sequence_number(const T& packet) {
    std::cout << "  Sequence check: #" << packet.sequence_number;
    if (packet.sequence_number > 1000) {
        std::cout << " (Large sequence number)";
    }
    std::cout << "\n";
}

// Process any packet that has timestamp
template<HasTimestamp T>
void check_timestamp(const T& packet) {
    std::cout << "  Timestamp: " << packet.timestamp << " ns\n";
}

// Process any packet with price data
template<HasPriceData T>
void check_prices(const T& packet) {
    double bid = static_cast<double>(packet.bid_price) / 10000.0;
    double ask = static_cast<double>(packet.ask_price) / 10000.0;
    std::cout << "  Bid: $" << std::fixed << std::setprecision(4) << bid 
              << " / Ask: $" << ask << "\n";
}

// Process complete market data packets (requires all fields)
template<MarketDataPacket T>
void process_market_data(const T& packet) {
    std::cout << "Processing market data packet:\n";
    check_timestamp(packet);
    check_sequence_number(packet);
    std::cout << "  Symbol ID: " << packet.symbol_id << "\n";
}

// ============================================================================
// PART 5: CRTP HANDLERS WITH CONCEPTS
// ============================================================================

/*
 * Combine CRTP with concepts for type-safe handlers!
 * 
 * Now the base class can enforce that derived classes
 * work with valid packet types
 */

struct HandlerStats {
    uint64_t packet_count = 0;
    uint64_t last_sequence = 0;
};

// Base handler requires packets have sequence number
template<typename Derived, HasSequenceNumber PacketT>
class PacketHandlerWithConcept {
public:
    void process(const PacketT& packet) {
        stats.packet_count++;
        stats.last_sequence = packet.sequence_number;
        
        // Dispatch to derived class
        static_cast<Derived*>(this)->handle_impl(packet);
    }
    
    HandlerStats stats;
};

// Example: Quote handler (requires price data)
class QuoteHandlerWithConcept : public PacketHandlerWithConcept<QuoteHandlerWithConcept, QuoteUpdatePacket> {
public:
    void handle_impl(const QuoteUpdatePacket& packet) {
        double bid = static_cast<double>(packet.bid_price) / 10000.0;
        double ask = static_cast<double>(packet.ask_price) / 10000.0;
        std::cout << "Quote handler: bid=$" << bid << " ask=$" << ask << "\n";
    }
};

// Example: Trade handler (requires symbol)
class TradeHandlerWithConcept : public PacketHandlerWithConcept<TradeHandlerWithConcept, TradeReportPacket> {
public:
    void handle_impl(const TradeReportPacket& packet) {
        std::cout << "Trade handler: symbol=" << packet.symbol_id 
                  << " shares=" << packet.shares << "\n";
    }
};

// ============================================================================
// PART 6: COMPARISON - SFINAE vs CONCEPTS
// ============================================================================

void demo_sfinae_vs_concepts() {
    std::cout << "╔════════════════════════════════════════════════════════════╗\n";
    std::cout << "║ SFINAE TRAITS vs C++20 CONCEPTS COMPARISON                ║\n";
    std::cout << "╚════════════════════════════════════════════════════════════╝\n\n";
    
    std::cout << "SFINAE TRAITS (Old Way):\n";
    std::cout << "  Syntax:  has_sequence_number_sfinae<MyPacket>\n";
    std::cout << "  Returns: true_type or false_type\n";
    std::cout << "  Readable: Somewhat cryptic (compiles return types)\n";
    std::cout << "  Error msgs: Confusing (template instantiation errors)\n";
    std::cout << "  Usage: if constexpr, enable_if, SFINAE tricks\n\n";
    
    std::cout << "C++20 CONCEPTS (Modern Way):\n";
    std::cout << "  Syntax:  template<HasSequenceNumber T> void func(T t)\n";
    std::cout << "  Returns: Concept is satisfied or not (yes/no)\n";
    std::cout << "  Readable: Crystal clear! States requirements upfront\n";
    std::cout << "  Error msgs: Explicit! \"Concept not satisfied: ...\"\n";
    std::cout << "  Usage: template parameter, requires clause, overloading\n\n";
    
    std::cout << "KEY DIFFERENCES:\n";
    std::cout << "  Concepts are EXPLICIT constraints\n";
    std::cout << "  Concepts give BETTER error messages\n";
    std::cout << "  Concepts DOCUMENT intent (this is a requirement)\n";
    std::cout << "  Concepts enable CONCEPT OVERLOADING (multiple definitions)\n";
    std::cout << "  Concepts are the C++20+ STANDARD approach\n\n";
}

// ============================================================================
// PART 7: TESTING BOTH APPROACHES
// ============================================================================

void test_field_detection() {
    std::cout << "╔════════════════════════════════════════════════════════════╗\n";
    std::cout << "║ FIELD DETECTION: SFINAE TRAITS                            ║\n";
    std::cout << "╚════════════════════════════════════════════════════════════╝\n\n";
    
    std::cout << "SystemEventPacket (SFINAE traits):\n";
    std::cout << "  has_sequence_number: " << std::boolalpha << has_sequence_number_sfinae<SystemEventPacket> << "\n";
    std::cout << "  has_timestamp: " << has_timestamp_sfinae<SystemEventPacket> << "\n";
    std::cout << "  has_symbol_id: " << has_symbol_id_sfinae<SystemEventPacket> << "\n";
    std::cout << "  has_price_data: " << has_price_data_sfinae<SystemEventPacket> << "\n\n";
    
    std::cout << "TradeReportPacket (SFINAE traits):\n";
    std::cout << "  has_sequence_number: " << has_sequence_number_sfinae<TradeReportPacket> << "\n";
    std::cout << "  has_timestamp: " << has_timestamp_sfinae<TradeReportPacket> << "\n";
    std::cout << "  has_symbol_id: " << has_symbol_id_sfinae<TradeReportPacket> << "\n";
    std::cout << "  has_price_data: " << has_price_data_sfinae<TradeReportPacket> << "\n\n";
    
    std::cout << "QuoteUpdatePacket (SFINAE traits):\n";
    std::cout << "  has_sequence_number: " << has_sequence_number_sfinae<QuoteUpdatePacket> << "\n";
    std::cout << "  has_timestamp: " << has_timestamp_sfinae<QuoteUpdatePacket> << "\n";
    std::cout << "  has_symbol_id: " << has_symbol_id_sfinae<QuoteUpdatePacket> << "\n";
    std::cout << "  has_price_data: " << has_price_data_sfinae<QuoteUpdatePacket> << "\n\n";
}

void test_concepts() {
    std::cout << "╔════════════════════════════════════════════════════════════╗\n";
    std::cout << "║ FIELD DETECTION: C++20 CONCEPTS                           ║\n";
    std::cout << "╚════════════════════════════════════════════════════════════╝\n\n";
    
    std::cout << "Compile-time checks (no runtime output, checked at compile):\n";
    std::cout << "  SystemEventPacket satisfies HasSequenceNumber? " 
              << std::boolalpha << HasSequenceNumber<SystemEventPacket> << "\n";
    std::cout << "  TradeReportPacket satisfies HasPriceData? " 
              << HasPriceData<TradeReportPacket> << "\n";
    std::cout << "  QuoteUpdatePacket satisfies MarketDataPacket? " 
              << MarketDataPacket<QuoteUpdatePacket> << "\n";
    std::cout << "  SystemEventPacket satisfies MarketDataPacket? " 
              << MarketDataPacket<SystemEventPacket> << "\n\n";
}

void demo_concept_templates() {
    std::cout << "╔════════════════════════════════════════════════════════════╗\n";
    std::cout << "║ USING CONCEPTS IN TEMPLATE FUNCTIONS                      ║\n";
    std::cout << "╚════════════════════════════════════════════════════════════╝\n\n";
    
    SystemEventPacket sys_evt;
    sys_evt.timestamp = 1000000000;
    sys_evt.sequence_number = 42;
    sys_evt.event_code = 'O';
    
    std::cout << "Processing SystemEventPacket:\n";
    check_timestamp(sys_evt);
    check_sequence_number(sys_evt);
    std::cout << "\n";
    
    TradeReportPacket trade;
    trade.timestamp = 1000010000;
    trade.sequence_number = 43;
    trade.symbol_id = 100;
    trade.shares = 500;
    trade.price = 150 * 10000;
    
    std::cout << "Processing TradeReportPacket:\n";
    check_timestamp(trade);
    check_sequence_number(trade);
    std::cout << "  Symbol ID: " << trade.symbol_id << "\n\n";
    
    QuoteUpdatePacket quote;
    quote.timestamp = 1000020000;
    quote.sequence_number = 44;
    quote.symbol_id = 100;
    quote.bid_price = 150 * 10000;
    quote.ask_price = 150 * 10000 + 1;
    quote.bid_size = 1000;
    quote.ask_size = 1000;
    
    std::cout << "Processing QuoteUpdatePacket:\n";
    check_timestamp(quote);
    check_sequence_number(quote);
    check_prices(quote);
    std::cout << "\n";
}

void demo_crtp_with_concepts() {
    std::cout << "╔════════════════════════════════════════════════════════════╗\n";
    std::cout << "║ CRTP HANDLERS WITH CONCEPTS                               ║\n";
    std::cout << "╚════════════════════════════════════════════════════════════╝\n\n";
    
    QuoteUpdatePacket quote;
    quote.timestamp = 1000000000;
    quote.sequence_number = 1;
    quote.symbol_id = 100;
    quote.bid_price = 99 * 10000;
    quote.ask_price = 100 * 10000;
    
    QuoteHandlerWithConcept quote_handler;
    quote_handler.process(quote);
    std::cout << "Handler stats: " << quote_handler.stats.packet_count 
              << " packets, sequence #" << quote_handler.stats.last_sequence << "\n\n";
    
    TradeReportPacket trade;
    trade.timestamp = 1000000100;
    trade.sequence_number = 2;
    trade.symbol_id = 100;
    trade.shares = 1000;
    trade.price = 99 * 10000;
    
    TradeHandlerWithConcept trade_handler;
    trade_handler.process(trade);
    std::cout << "Handler stats: " << trade_handler.stats.packet_count 
              << " packets, sequence #" << trade_handler.stats.last_sequence << "\n\n";
}

// ============================================================================
// MAIN
// ============================================================================

int main() {
    std::cout << "\n";
    std::cout << "╔════════════════════════════════════════════════════════════╗\n";
    std::cout << "║ TRADING SYSTEMS: C++20 CONCEPTS vs SFINAE TRAITS          ║\n";
    std::cout << "╚════════════════════════════════════════════════════════════╝\n\n";
    
    demo_sfinae_vs_concepts();
    test_field_detection();
    test_concepts();
    demo_concept_templates();
    demo_crtp_with_concepts();
    
    std::cout << "╔════════════════════════════════════════════════════════════╗\n";
    std::cout << "║ SUMMARY                                                    ║\n";
    std::cout << "╚════════════════════════════════════════════════════════════╝\n\n";
    
    std::cout << "SFINAE TRAITS (Section 2):\n";
    std::cout << "  - Use when need backward compatibility (pre-C++20)\n";
    std::cout << "  - Complex syntax but powerful\n";
    std::cout << "  - Hard to understand error messages\n";
    std::cout << "  - Pattern: Try compile return type, SFINAE rejects failures\n\n";
    
    std::cout << "C++20 CONCEPTS (Section 3):\n";
    std::cout << "  - Modern, clean, readable approach\n";
    std::cout << "  - Explicit requirements stated upfront\n";
    std::cout << "  - Better error messages\n";
    std::cout << "  - Can be used in template parameters and requires clauses\n\n";
    
    std::cout << "USING CONCEPTS:\n";
    std::cout << "  template<HasSequenceNumber T> void func(T t)\n";
    std::cout << "  - Much cleaner than SFINAE enable_if tricks\n";
    std::cout << "  - Intent is immediately clear\n";
    std::cout << "  - Compiler rejects incompatible types with good error\n\n";
    
    std::cout << "BEST PRACTICE:\n";
    std::cout << "  - New code: Use concepts (C++20+)\n";
    std::cout << "  - Existing code: SFINAE still works\n";
    std::cout << "  - HFT systems: Both compile to zero overhead\n";
    std::cout << "  - All checks happen at compile time\n";
    std::cout << "  - Zero runtime cost either way\n\n";
    
    return 0;
}

/*
 * KEY INSIGHTS:
 * 
 * Both SFINAE and Concepts achieve the same goal:
 * Compile-time type checking with zero runtime overhead
 * 
 * But concepts are:
 * - More readable
 * - More explicit
 * - Have better error messages
 * - The modern C++ way
 * 
 * SFINAE is:
 * - Still useful for older C++ versions
 * - More flexible for advanced tricks
 * - Backward compatible
 * 
 * For trading systems:
 * - Use concepts for new code
 * - Both have zero runtime overhead
 * - Type safety at compile time
 * - No performance penalty
 */
