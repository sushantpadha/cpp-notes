/*
 * C++ TEMPLATE ARGUMENT DEDUCTION: CORE CONCEPTS & PATTERNS
 * 
 * References:
 * - https://en.cppreference.com/w/cpp/language/template_argument_deduction
 * - https://en.cppreference.com/w/cpp/language/reference
 * - https://en.cppreference.com/w/cpp/language/dependent_name
 * - https://en.cppreference.com/w/cpp/language/decltype
 * - https://en.cppreference.com/w/cpp/language/class_template_argument_deduction
 * 
 * KEY INSIGHT: Deduction is the compiler's attempt to figure out template
 * parameters from actual arguments. Understanding when it succeeds, fails,
 * and gets confused is essential for writing predictable templates.
 */

#include <iostream>
#include <vector>
#include <memory>
#include <type_traits>
#include <utility>
#include <array>

// ============================================================================
// PART 1: BY-VALUE BASICS AND THE STRIPPING RULE
// ============================================================================

/*
 * THE FUNDAMENTAL RULE: When a template parameter appears as a by-value
 * parameter (just T, not T& or T*), the compiler deduces T by STRIPPING
 * top-level references and cv-qualifiers from the argument.
 * 
 * WHY? Because the function receives a copy anyway. The const/reference
 * nature of the original is irrelevant.
 */

template<typename T>
void by_value(T x) {
    std::cout << "  T deduced\n";
}

void demo_by_value() {
    std::cout << "=== BY-VALUE: Stripping Rule ===\n";
    int i = 5;
    const int ci = 10;
    int& ri = i;
    const int& cri = ci;
    
    by_value(i);                       // T = int
    by_value(ci);                      // T = int (const stripped)
    by_value(ri);                      // T = int (& stripped)
    by_value(cri);                     // T = int (both stripped)
    std::cout << "\n";
}

// ============================================================================
// PART 2: REFERENCES AND THE NON-STRIPPING RULE
// ============================================================================

/*
 * TWIST: When the parameter IS a reference (T& or const T&), the reference
 * nature DOES matter, and const becomes part of T.
 * 
 * For T&: the argument's const/volatile ARE added to T's deduction.
 * For const T&: the const is in the parameter, not deduced; T is base type.
 * 
 * This is why const T& is so useful: it accepts anything (lvalues, rvalues,
 * const, non-const) because the const is fixed in the parameter.
 */

template<typename T>
void lvalue_ref(T& x) {
    // Accepts only lvalues; const becomes part of T
}

template<typename T>
void const_ref(const T& x) {
    // Accepts anything; const is parameter's job, T is base type
}

void demo_references() {
    std::cout << "=== REFERENCES: Different Deduction ===\n";
    int i = 5;
    const int ci = 10;
    
    lvalue_ref(i);                     // T = int
    lvalue_ref(ci);                    // T = const int (const part of T)
    // lvalue_ref(5);                  // ERROR: rvalue can't bind to &
    
    const_ref(i);                      // T = int
    const_ref(ci);                     // T = int (not const; fixed in param)
    const_ref(5);                      // T = int (temporary OK with const&)
    std::cout << "  const& accepts everything\n\n";
}

// ============================================================================
// PART 3: REFERENCE COLLAPSING—THE HIDDEN HERO
// ============================================================================

/*
 * MAGIC RULE: T&& is special. When you deduce T from an lvalue, T becomes
 * an lvalue reference type. Then T&& + reference = reference collapsing.
 * 
 *   & & → &
 *   && & → &
 *   & && → &
 *   && && → &&
 * 
 * RESULT: T&& accepts both lvalues and rvalues, deducing T differently for each.
 * This is perfect forwarding's foundation.
 * 
 * For an lvalue: T deduces as int&, then int& && collapses to int&.
 * For an rvalue: T deduces as int, then int&& stays int&&.
 * 
 * Then std::forward<T> casts back to the original category.
 */

void inner_lvalue(int& x) { std::cout << "    inner(int&)\n"; }
void inner_rvalue(int&& x) { std::cout << "    inner(int&&)\n"; }

template<typename T>
void perfect_forward(T&& arg) {
    // T deduced differently for lvalue vs rvalue
    // std::forward<T> casts back to original category
    inner_lvalue(std::forward<T>(arg));  // Won't match for rvalues
}

void demo_collapsing() {
    std::cout << "=== REFERENCE COLLAPSING: The Forwarding Magic ===\n";
    int i = 5;
    
    perfect_forward(i);                // T = int&, arg is int&, forwards as int&
    perfect_forward(5);                // T = int, arg is int&&, forwards as int&&
    std::cout << "\n";
}

// ============================================================================
// PART 4: CONSISTENCY—THE FAILURE POINT
// ============================================================================

/*
 * GOTCHA: If T appears multiple times and deduces DIFFERENTLY, compilation fails.
 * This is not SFINAE; this is an ERROR. No fallback.
 * 
 * The compiler doesn't do implicit conversions during deduction, only exact match.
 * 
 * SOLUTION: Use explicit template arguments, or the identity pattern.
 ! why does it work? coz if `T` occurs to the left of the :: operator, the param type is NOT DEDUCED based on value being passed
 ! that's why implicit cast can work
 */

template<typename T>
T add(T a, T b) { return a + b; }

// Fix: identity pattern prevents second param from deducing
template<typename T>
struct identity { typedef T type; };

template<typename T>
void good_add(T a, typename identity<T>::type b) {
    // b is in a non-deduced context now; T from 'a' doesn't conflict
}

// ! modern way: use std::type_identity_t<T>

void demo_consistency() {
    std::cout << "=== CONSISTENCY: When Deduction Fails ===\n";
    
    auto r1 = add(1, 2);               // T = int for both, OK
    std::cout << "  add(1, 2) = " << r1 << "\n";
    
    // add(1L, 1);                     // ERROR: T deduced as both long and int
    
    auto r2 = add<long>(1L, 1);        // Explicit fix
    std::cout << "  add<long>(1L, 1) = " << r2 << "\n";
    
    good_add(std::vector<int>(), 5);   // identity prevents conflict
    std::cout << "  identity pattern: second param doesn't deduce\n\n";
}

// ============================================================================
// PART 5: NON-DEDUCED CONTEXTS
// ============================================================================

/*
 * RULE: Some positions don't participate in deduction.
 * 
 * Return types don't deduce:
 *   template<typename T> T get();        // Must write get<int>()
 * 
 * Default arguments don't deduce:
 *   template<typename T> void f(int x, T y = T());  // T from x, not default
 * 
 * Nested in other types (sometimes):
 *   template<typename T> void f(std::vector<T>);    // T CAN deduce here
 *   template<typename T> void f(std::vector<T>::iterator);  // T CANNOT deduce
 * 
 * The second case is tricky: you're asking for a specific dependent type,
 * not deducing from the container itself.
 */

template<typename T>
T non_deduced_return(int x) {
    return static_cast<T>(x);
}

void demo_nondeduced() {
    std::cout << "=== NON-DEDUCED CONTEXTS ===\n";
    
    // auto r = non_deduced_return(5);  // ERROR: can't deduce T from return
    auto r = non_deduced_return<double>(5);  // Must specify
    std::cout << "  Return type: must specify template argument\n\n";
}

// ============================================================================
// PART 6: PITFALL—ARRAY AND FUNCTION DECAY
// ============================================================================

/*
 * GOTCHA: Arrays decay to pointers; function names decay to function pointers.
 * 
 * template<typename T> void f(T x);
 * int arr[10];
 * f(arr);                    // T = int*, NOT int[10]
 * 
 * FIX: Use a reference to prevent decay:
 * template<typename T> void f(T& x);
 * f(arr);                    // T = int[10]
 * 
 * Similarly for functions:
 * void handler() {}
 * f(handler);                // T = void (*)() if f(T), or void (&)() if f(T&)
 */

template<typename T>
void array_decay_by_value(T arr) {
    // T = int* (array decayed)
}

template<typename T>
void array_nodeacy(T& arr) {
    // T = int[N] (reference prevents decay)
}

void demo_decay() {
    std::cout << "=== DECAY: Arrays & Functions ===\n";
    int arr[10] = {0};
    
    // array_decay_by_value(arr);      // T = int*
    array_nodeacy(arr);                // T = int[10]
    std::cout << "  Use references to prevent array decay\n\n";
}

// ============================================================================
// PART 7: AUTO AND DECLTYPE—DIFFERENT PHILOSOPHIES
// ============================================================================

/*
 * AUTO: Follows by-value template deduction rules. Strips references/const.
 *   auto x = lvalue_ref;           // x: the base type (not ref)
 *   auto& y = lvalue_ref;          // y: reference (explicit)
 *   auto&& z = lvalue_ref;         // z: reference (forwarding + lvalue)
 * 
 * DECLTYPE: Preserves EXACT type including references and const.
 *   decltype(lvalue_ref) → reference type
 *   decltype(const_var) → const type
 * 
 * KEY INSIGHT: decltype(auto) = auto deduction + decltype semantics.
 * Useful for return types that should preserve reference nature.
 */

void demo_auto_vs_decltype() {
    std::cout << "=== AUTO vs DECLTYPE ===\n";
    int i = 5;
    int& ri = i;
    
    auto a = ri;                       // int (& stripped)
    decltype(ri) b = i;                // int& (preserved)
    decltype(auto) c = ri;             // int& (preserved, like decltype)
    
    std::cout << "  auto strips refs; decltype preserves them\n\n";
}

// ============================================================================
// PART 8: CONCEPTS AND SFINAE—CONSTRAINT CHECKING
// ============================================================================

/*
 * SFINAE (Substitution Failure Is Not An Error):
 * If template instantiation fails, that overload is discarded (not an error).
 * This lets you conditionally enable overloads via std::enable_if.
 * 
 * CONCEPTS (C++20):
 * Cleaner syntax for stating constraints. Compiler rejects with clear error
 * if constraint not satisfied.
 * 
 * Both solve the same problem: make some overloads unavailable for some types.
 * Concepts are preferred; they're more readable and give better errors.
 */

// SFINAE approach
template<typename T>
typename std::enable_if<std::is_integral_v<T>, T>::type
sfinae_process(T x) {
    return x * 2;
}

// Concepts approach (C++20)
template<typename T>
requires std::integral<T>
T concept_process(T x) {
    return x * 2;
}

void demo_constraints() {
    std::cout << "=== CONSTRAINTS: SFINAE vs Concepts ===\n";
    
    auto r1 = sfinae_process(5);       // OK: int is integral
    auto r2 = concept_process(5);      // OK: int satisfies std::integral<T>
    
    // sfinae_process(3.14);            // ERROR: enable_if fails, SFINAE removes overload
    // concept_process(3.14);           // ERROR: std::integral<double> not satisfied
    
    std::cout << "  Concepts are cleaner; SFINAE is older but still works\n\n";
}

// ============================================================================
// PART 9: CLASS TEMPLATE ARGUMENT DEDUCTION (CTAD)
// ============================================================================

/*
 * C++17 FEATURE: Deduction guides let classes deduce their template arguments
 * from constructor arguments, like functions do.
 * 
 * WITHOUT CTAD (before C++17):
 *   std::vector<int> v{1, 2, 3};      // Must specify <int>
 * 
 * WITH CTAD (C++17+):
 *   std::vector v{1, 2, 3};           // Deduces vector<int> from initializer
 * 
 * The compiler uses the constructor signature to deduce template parameters.
 * You can also write explicit deduction guides.
 * 
 * DEDUCTION GUIDE:
 *   template<typename T>
 *   std::vector(std::initializer_list<T>) -> std::vector<T>;
 *   
 * This tells the compiler: "If you see vector{...}, deduce T from the list."
 * 
 * WHY USEFUL?
 * - Reduces boilerplate (no need to repeat template args)
 * - Pair, tuple, array all support CTAD now
 * - User-defined classes can have deduction guides too
 */

// Example: custom class with CTAD
template<typename T>
class Wrapper {
public:
    Wrapper(T val) : value(val) {}
    T get() { return value; }
private:
    T value;
};

// Deduction guide
template<typename T>
Wrapper(T) -> Wrapper<T>;

void demo_ctad() {
    std::cout << "=== CLASS TEMPLATE ARGUMENT DEDUCTION (CTAD) ===\n";
    
    // Before C++17, you'd write: std::vector<int> v{1, 2, 3};
    std::vector v{1, 2, 3};            // C++17: deduces vector<int>
    std::cout << "  std::vector v{1, 2, 3} deduces vector<int>\n";
    
    Wrapper w(42);                     // Deduces Wrapper<int> via guide
    std::cout << "  Wrapper w(42) deduces Wrapper<int>\n";
    
    std::pair p{1, 2.5};               // Deduces pair<int, double>
    std::cout << "  std::pair p{1, 2.5} deduces pair<int, double>\n\n";
}

// ============================================================================
// PART 10: COMMON PATTERNS AND IDIOMS
// ============================================================================

/*
 * PATTERN 1: Make a template that works with container's element type
 * 
 * template<typename Container>
 * typename Container::value_type sum(const Container& c);
 * 
 * Works because Container is deduced from argument, then Container::value_type
 * is accessible.
 */

template<typename Container>
typename Container::value_type first_elem(const Container& c) {
    return *c.begin();
}

/*
 * PATTERN 2: Prevent deduction with identity (useful for default args)
 * 
 * template<typename T>
 * void f(std::vector<T> v, typename identity<T>::type x = T());
 * 
 * Now x's type depends on v's type, not on the argument to x.
 */

template<typename T>
struct id { typedef T type; };

template<typename T>
void safe_default(std::vector<T> v, typename id<T>::type x = T()) {}

/*
 * PATTERN 3: Return type deduction that preserves references
 * 
 * template<typename T>
 * decltype(auto) get(T& container) { return container[0]; }
 * 
 * If container[0] is an lvalue ref, return is lvalue ref.
 */

template<typename T>
decltype(auto) get_ref(T& c) {
    return c[0];
}

void demo_patterns() {
    std::cout << "=== COMMON PATTERNS ===\n";
    
    std::vector<int> v{1, 2, 3};
    auto first = first_elem(v);
    std::cout << "  Container::value_type pattern works\n";
    
    safe_default(v);
    std::cout << "  Identity pattern prevents deduction conflicts\n";
    
    auto& elem = get_ref(v);
    std::cout << "  decltype(auto) preserves references\n\n";
}

// ============================================================================
// PART 11: KEY PITFALLS AND UNINTUITIVE BEHAVIOR
// ============================================================================

/*
 * PITFALL 1: Const is part of T in references, not in by-value params.
 *   void f(T x);        // T = int, regardless of const
 *   void f(T& x);       // T = const int if arg is const
 * 
 * PITFALL 2: Implicit conversions DON'T happen during deduction.
 *   add(1, 1.0);        // ERROR: T can't be both int and double
 * 
 * PITFALL 3: Nested template types require typename.
 *   typename T::value_type x;  // typename required if T depends on param
 * 
 * PITFALL 4: Dependent template members require ::template.
 *   T::template foo<int>();   // ::template required for parsing
 * 
 * PITFALL 5: Initializer lists have special deduction rules.
 *   template<typename T> void f(std::initializer_list<T> list);
 *   f({1, 2, 3});       // T = int, deduced from list
 *   
 *   But if list is NOT the parameter:
 *   template<typename T> void f(T x);
 *   f({1, 2, 3});       // ERROR: can't deduce T from initializer_list
 */

void demo_pitfalls() {
    std::cout << "=== KEY PITFALLS ===\n";
    
    // Pitfall 1
    int i = 5;
    const int ci = 10;
    // Passing ci to f(T&) deduces T = const int, not int
    std::cout << "  Const becomes part of T in reference parameters\n";
    
    // Pitfall 2
    // add(1, 1.0);  // Won't compile: deduction fails, not an implicit conversion
    std::cout << "  Deduction requires exact match (no implicit conversions)\n";
    
    // Pitfall 3
    // typename T::value_type x;  // Required when T depends on template param
    std::cout << "  Dependent types need typename keyword\n";
    
    // Pitfall 4
    // T::template foo<int>();  // Required for parsing
    std::cout << "  Dependent templates need ::template keyword\n";
    
    std::cout << "\n";
}

// ============================================================================
// MAIN
// ============================================================================

int main() {
    std::cout << "\n"
              << "╔═══════════════════════════════════════════════════╗\n"
              << "║     TEMPLATE ARGUMENT DEDUCTION: CORE GUIDE      ║\n"
              << "╚═══════════════════════════════════════════════════╝\n\n";
    
    demo_by_value();
    demo_references();
    demo_collapsing();
    demo_consistency();
    demo_nondeduced();
    demo_decay();
    demo_auto_vs_decltype();
    demo_constraints();
    demo_ctad();
    demo_patterns();
    demo_pitfalls();
    
    std::cout << "╔═══════════════════════════════════════════════════╗\n"
              << "║          ALL EXAMPLES RAN SUCCESSFULLY           ║\n"
              << "╚═══════════════════════════════════════════════════╝\n\n";
    
    return 0;
}

/*
 * QUICK REFERENCE:
 * 
 * 1. By-value (T):           Strips const/ref from T
 * 2. Lvalue ref (T&):        Const becomes part of T
 * 3. Const ref (const T&):   Const in param, T is base type
 * 4. Pointer (T*):           Extract pointed-to type
 * 5. Rvalue ref (T&&):       Reference collapsing; enables forwarding
 * 6. Multiple T's:           Must deduce consistently or fail
 * 7. Return types:           Non-deduced; must specify explicitly
 * 8. Identity pattern:       Prevents unwanted deduction
 * 9. SFINAE:                 Failed substitution removes overload
 * 10. Concepts:              C++20 cleaner constraint syntax
 * 11. CTAD:                  C++17 deduces class template args
 * 12. Arrays/functions:      Decay to pointers; use & to prevent
 * 13. auto:                  Like by-value template deduction
 * 14. decltype:              Preserves exact type (refs, const)
 * 15. decltype(auto):        Preserves refs while using auto deduction
 */