/*
 * DECLTYPE, ID-EXPRESSIONS, AND VALUE CATEGORIES
 * 
 * Key idea: decltype treats id-expressions (bare names) differently from
 * other expressions. And RVO/NRVO depends on value categories.
 * 
 * https://en.cppreference.com/w/cpp/language/decltype
 * https://en.cppreference.com/w/cpp/language/value_category
 */

#include <iostream>
#include <string>
#include <utility>
#include <type_traits>

// ============================================================================
// TYPE DECOMPOSITION HELPER
// ============================================================================

/*
 * Template trait to decompose a type into:
 * - Base type (without cv-qualifiers and references)
 * - Whether it's const
 * - Whether it's volatile
 * - Whether it's a reference (and what kind)
 * 
 * Usage: pass an expression type via decltype, get the breakdown
 */

template<typename T>
struct decompose;

// Specialization for non-const, non-volatile, non-reference
template<typename T>
struct decompose {
    using base = T;
    static constexpr bool is_const = false;
    static constexpr bool is_volatile = false;
    static constexpr bool is_lvalue_ref = false;
    static constexpr bool is_rvalue_ref = false;
    static constexpr bool is_ref = false;
    
    static void print() {
        std::cout << "    Base: " << typeid(T).name() << "\n";
        std::cout << "    const: no, volatile: no, ref: none\n";
    }
};

// const T
template<typename T>
struct decompose<const T> {
    using base = T;
    static constexpr bool is_const = true;
    static constexpr bool is_volatile = false;
    static constexpr bool is_lvalue_ref = false;
    static constexpr bool is_rvalue_ref = false;
    static constexpr bool is_ref = false;
    
    static void print() {
        std::cout << "    Base: " << typeid(T).name() << "\n";
        std::cout << "    const: YES, volatile: no, ref: none\n";
    }
};

// T&
template<typename T>
struct decompose<T&> {
    using base = std::remove_const_t<T>;
    static constexpr bool is_const = std::is_const_v<T>;
    static constexpr bool is_volatile = std::is_volatile_v<T>;
    static constexpr bool is_lvalue_ref = true;
    static constexpr bool is_rvalue_ref = false;
    static constexpr bool is_ref = true;
    
    static void print() {
        std::cout << "    Base: " << typeid(base).name() << "\n";
        std::cout << "    const: " << (is_const ? "YES" : "no") << ", "
                  << "volatile: " << (is_volatile ? "YES" : "no") << ", "
                  << "ref: lvalue (&)\n";
    }
};

// T&&
template<typename T>
struct decompose<T&&> {
    using base = std::remove_const_t<T>;
    static constexpr bool is_const = std::is_const_v<T>;
    static constexpr bool is_volatile = std::is_volatile_v<T>;
    static constexpr bool is_lvalue_ref = false;
    static constexpr bool is_rvalue_ref = true;
    static constexpr bool is_ref = true;
    
    static void print() {
        std::cout << "    Base: " << typeid(base).name() << "\n";
        std::cout << "    const: " << (is_const ? "YES" : "no") << ", "
                  << "volatile: " << (is_volatile ? "YES" : "no") << ", "
                  << "ref: rvalue (&&)\n";
    }
};

// const T&
template<typename T>
struct decompose<const T&> {
    using base = T;
    static constexpr bool is_const = true;
    static constexpr bool is_volatile = false;
    static constexpr bool is_lvalue_ref = true;
    static constexpr bool is_rvalue_ref = false;
    static constexpr bool is_ref = true;
    
    static void print() {
        std::cout << "    Base: " << typeid(T).name() << "\n";
        std::cout << "    const: YES, volatile: no, ref: lvalue (&)\n";
    }
};

// ============================================================================
// PART 1: ID-EXPRESSION VS NON-ID-EXPRESSION
// ============================================================================

void demo_id_expression() {
    std::cout << "=== ID-EXPRESSION vs NON-ID-EXPRESSION ===\n";
    
    int x = 5;
    int& ref = x;
    
    std::cout << "Variable x (id-expression):\n";
    decompose<decltype(x)>::print();
    
    std::cout << "\nParenthesized x (non-id-expression):\n";
    decompose<decltype((x))>::print();
    
    std::cout << "\nReference ref (id-expression):\n";
    decompose<decltype(ref)>::print();
    
    std::cout << "\nParenthesized ref (non-id-expression):\n";
    decompose<decltype((ref))>::print();
    
    std::cout << "\n";
}

// ============================================================================
// PART 2: EXPRESSION TYPES AND VALUE CATEGORIES
// ============================================================================

void demo_expressions() {
    std::cout << "=== EXPRESSION TYPES ===\n";
    
    int x = 5;
    int arr[10] = {0};
    
    std::cout << "x + 0 (prvalue rvalue expression):\n";
    decompose<decltype(x + 0)>::print();
    
    std::cout << "\narr[0] (lvalue from operator[]):\n";
    decompose<decltype(arr[0])>::print();
    
    std::cout << "\nstd::move(x) (xvalue from std::move):\n";
    decompose<decltype(std::move(x))>::print();
    
    std::cout << "\n";
}

// ============================================================================
// PART 3: CONST REFERENCES AND ID-EXPRESSIONS
// ============================================================================

void demo_const_ref_idexpr() {
    std::cout << "=== CONST REFERENCES ===\n";
    
    int x = 5;
    const int cx = 10;
    int& ref = x;
    const int& cref = cx;
    
    std::cout << "const int cx (id-expression):\n";
    decompose<decltype(cx)>::print();
    
    std::cout << "\nconst int& cref (id-expression):\n";
    decompose<decltype(cref)>::print();
    
    std::cout << "\nParenthesized const int& (non-id-expression):\n";
    decompose<decltype((cref))>::print();
    
    std::cout << "\n";
}

// ============================================================================
// PART 4: RVO AND TERNARY VS IF-ELSE
// ============================================================================

/*
 * KEY INSIGHT:
 * 
 * Ternary operator: return condition ? a : b;
 *   - a and b are lvalues (already constructed)
 *   - ternary selects one, creates a temporary copy
 *   - result is a prvalue, but it's a COPY of a or b
 *   - RVO cannot apply (the object isn't being constructed in-place)
 * 
 * If-else: if (cond) return a; else return b;
 *   - each return is a separate statement
 *   - compiler can apply NRVO (Named Return Value Opt)
 *   - if returns are prvalues (temp objects), RVO applies
 *   - object is constructed in the return slot directly
 */

struct Widget {
    int id;
    
    Widget(int i) : id(i) {
        std::cout << "      [ctor called: Widget(" << i << ", ...)]\n";
    }
    
    Widget(const Widget& other) : id(other.id) {
        std::cout << "      [copy ctor: Widget(const Widget&)]\n";
    }
    
    Widget(Widget&& other) noexcept : id(other.id) {
        std::cout << "      [move ctor: Widget(Widget&&)]\n";
    }
    
    ~Widget() {
        std::cout << "      [dtor: ~Widget(" << id << ")]\n";
    }
};

// Returns lvalues via ternary: forces copy
Widget get_via_ternary(bool choice) {
    Widget a(1);
    Widget b(2);
    std::cout << "    ternary: selecting and copying\n";
    decompose<decltype(choice ? a : b)>::print();
    return choice ? a : b;  // ! COPY! ternary selects then copies
}

// Returns prvalues via if-else: RVO can apply
Widget get_via_ifelse(bool choice) {
    std::cout << "    if-else: constructing in return slot\n";
    auto a = Widget(1);
    auto b = Widget(2); 
    if (choice) {
        decompose<decltype(a)>::print();
        return a;
    } else {
        decompose<decltype(b)>::print();
        return b;
    }
    // ! Move ctor!
}

// Returns temporaries via ternary: !!!
Widget get_via_ternary_temp(bool choice) {
    std::cout << "    ternary with temps: creates and copies\n";
    decompose<decltype(choice ? Widget(1) : Widget(2))>::print();
    return choice ? Widget(1) : Widget(2);
    // ! URVO TAKES PLACE: full elision, only one ctor is called!
}

void demo_rvo() {
    std::cout << "=== RVO: TERNARY vs IF-ELSE ===\n";
    
    std::cout << "\nCase 1: Ternary of lvalues\n";
    {
        std::cout << "  Entering scope\n";
        Widget w = get_via_ternary(true);
        std::cout << "  Widget created\n";
    }
    std::cout << "  Exited scope\n";
    
    std::cout << "\nCase 2: If-else of prvalues (RVO can apply)\n";
    {
        std::cout << "  Entering scope\n";
        Widget w = get_via_ifelse(true);
        std::cout << "  Widget created\n";
    }
    std::cout << "  Exited scope\n";
    
    std::cout << "\nCase 3: Ternary of temporaries (still forces copy)\n";
    {
        // Read the assembly!
        // The caller-site passes the address of `w` to construct object in!
        std::cout << "  Entering scope\n";
        Widget w = get_via_ternary_temp(true);
        std::cout << "  Widget created\n";
    }
    std::cout << "  Exited scope\n";
    
    std::cout << "\n";
}

// ============================================================================
// PART 5: DECLTYPE AND DEDUCTION COMPARISON
// ============================================================================

/*
 * Key difference:
 * 
 * auto deduction:   Strips refs and const (like by-value template deduction)
 * decltype:         Preserves refs and const exactly
 * decltype(auto):   auto deduction, then decltype semantics on expression
 */

void demo_decltype_vs_auto() {
    std::cout << "=== DECLTYPE vs AUTO ===\n";
    
    int x = 5;
    int& ref = x;
    const int cx = 10;
    
    std::cout << "auto a = ref:\n";
    auto a = ref;
    decompose<decltype(a)>::print();
    
    std::cout << "\ndecltype(auto) b = ref:\n";
    decltype(auto) b = ref;
    decompose<decltype(b)>::print();
    
    std::cout << "\nauto c = cx:\n";
    auto c = cx;
    decompose<decltype(c)>::print();
    
    std::cout << "\ndecltype(auto) d = cx:\n";
    decltype(auto) d = cx;
    decompose<decltype(d)>::print();
    
    std::cout << "\n";
}

// ============================================================================
// MAIN
// ============================================================================

int main() {
    std::cout << "\n"
              << "╔═════════════════════════════════════════════════╗\n"
              << "║  DECLTYPE, ID-EXPRESSIONS, VALUE CATEGORIES    ║\n"
              << "╚═════════════════════════════════════════════════╝\n\n";
    
    demo_id_expression();
    demo_expressions();
    demo_const_ref_idexpr();
    demo_decltype_vs_auto();
    demo_rvo();
    
    std::cout << "╔═════════════════════════════════════════════════╗\n"
              << "║          ALL EXAMPLES COMPLETED                ║\n"
              << "╚═════════════════════════════════════════════════╝\n\n";
    
    return 0;
}

/*
 * QUICK REFERENCE:
 * 
 * ID-EXPRESSION:
 *   A bare name: x, ref, arr[0]
 *   decltype(id-expr) → declared type as-is
 *   decltype((id-expr)) → expression type (adds & for lvalue)
 * 
 * VALUE CATEGORIES:
 *   prvalue: temporary, result of ternary
 *   xvalue: result of std::move
 *   lvalue: named object, function parameter
 * 
 * DECLTYPE RULES:
 *   id-expression → declared type
 *   lvalue expr → T& (adds &)
 *   xvalue expr → T&& (adds &&)
 *   prvalue expr → T
 * 
 * AUTO VS DECLTYPE:
 *   auto: strips refs/const (by-value deduction)
 *   decltype: preserves refs/const exactly
 *   decltype(auto): auto deduction + decltype semantics
 * 
 * RVO/NRVO:
 *   Ternary: selects pre-constructed object, forces copy
 *   If-else: each return is separate, can elide copy
 *   Key: whether object is constructed in return slot or copied into it
 */