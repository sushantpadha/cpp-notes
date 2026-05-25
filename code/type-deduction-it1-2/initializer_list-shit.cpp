/*
 * INITIALIZER_LIST, UNIFORM INITIALIZATION & INITIALIZATION SEMANTICS
 * 
 * Topics:
 * 1. std::initializer_list - what it is, backing array, lifetime
 * 2. Uniform initialization {} - solves most vexing parse
 * 3. Narrowing conversions - prohibited in {} but allowed in ()
 * 4. Initializer-list constructors - take precedence in {} syntax
 * 5. Most vexing parse - parentheses ambiguity, brace solution
 * 6. CTAD and implicit conversions in initializer lists
 * 
 * References:
 * - https://en.cppreference.com/w/cpp/utility/initializer_list
 * - https://en.cppreference.com/w/cpp/language/list_initialization
 * - https://en.cppreference.com/w/cpp/language/direct_initialization
 */

#include <iostream>
#include <initializer_list>
#include <vector>
#include <string>
#include <memory>

// ============================================================================
// PART 1: WHAT IS std::initializer_list?
// ============================================================================

/*
 * KEY INSIGHT: std::initializer_list<T> is a LIGHTWEIGHT PROXY, not a container.
 * 
 * When you write: std::vector<int> v{1, 2, 3};
 * 
 * The compiler creates (roughly):
 *   const int __backing_array[3] = {1, 2, 3};  // array of const T
 *   std::initializer_list<int> il(__backing_array, __backing_array+3);
 *   v(il);  // passes proxy to constructor
 * 
 * Key properties:
 * - It's read-only (const T)
 * - No ownership of backing array
 * - Copying creates another proxy to same array (reference semantics)
 * - Backing array lifetime tied to initializer_list object
 * - Non-narrowing implicit conversions applied to each element
 */

struct CustomList {
    std::initializer_list<int> stored_ref;  // Stores reference to backing array
    
    CustomList(std::initializer_list<int> il) : stored_ref(il) {
        std::cout << "    CustomList constructed with " << il.size() << " elements\n";
    }
};

void demo_what_is_initializer_list() {
    std::cout << "=== WHAT IS std::initializer_list? ===\n";
    
    CustomList cl{1, 2, 3};  // Compiler creates backing array, passes proxy
    
    // The backing array persists as long as il does
    std::cout << "    Stored ref size: " << cl.stored_ref.size() << "\n";
    std::cout << "    Elements: ";
    for (int x : cl.stored_ref) {
        std::cout << x << " ";
    }
    std::cout << "\n\n";
}

// ============================================================================
// PART 2: NARROWING CONVERSIONS AND BRACE INITIALIZATION
// ============================================================================

/*
 * CRITICAL RULE: Brace initialization {} prevents narrowing conversions.
 * Parentheses initialization () allows them (with warnings).
 * 
 * Narrowing = implicit conversion that loses information:
 * - float to int (5.7 → 5)
 * - double to float
 * - wider integral to narrower (long to int)
 * - signed to unsigned (can change value)
 * 
 * EXCEPTION: constexpr values that fit are OK
 * - {5} to int (constexpr 5 fits)
 * - {5.0} to int (still narrowing, even if constexpr)
 */

void demo_narrowing() {
    std::cout << "=== NARROWING CONVERSIONS ===\n";
    
    // Parentheses: narrowing allowed (bad!)
    int a = 5.7;  // Compiles, 5.7 → 5 (data loss, silent)
    std::cout << "  int a = 5.7; → a = " << a << " (silent truncation)\n";
    
    // Braces: narrowing forbidden (good!)
    // int b{5.7};  // ERROR: narrowing conversion
    std::cout << "  int b{5.7}; → COMPILER ERROR (narrowing prevented)\n";
    
    // But constexpr double to int is STILL narrowing (no exception)
    // constexpr double d = 5.0;
    // int c{d};  // ERROR: float-point to int is always narrowing
    std::cout << "  int c{5.0}; (constexpr) → ERROR (float-to-int always narrows)\n";
    
    // Exception only applies to integral-to-integral (where value fits exactly)
    constexpr long ci{5};
    int c{ci};  // OK: integral-to-integral, value fits
    std::cout << "  int c{5}; (constexpr long) → OK (integral-to-integral)\n";
    
    // Float to float widening is OK
    double dd{5.0f};  // OK: float to double (widening)
    std::cout << "  double dd{5.0f}; → OK (widening)\n\n";
}

// ============================================================================
// PART 3: INITIALIZER-LIST CONSTRUCTORS AND PRECEDENCE
// ============================================================================

/*
 * RULE: When you use {} syntax, initializer-list constructors are PREFERRED.
 * 
 * struct S {
 *     S(int x, int y);              // ctor 1: normal
 *     S(std::initializer_list<int>);  // ctor 2: initializer-list
 * };
 * 
 * S s{1, 2};  // Calls ctor 2, NOT ctor 1!
 *             // Even though ctor 1 would work.
 *             // Initializer-list constructors take precedence in {} syntax.
 * 
 * This can be unintuitive with std::vector:
 * std::vector<int> v{5};        // Creates vector with 1 element: 5
 *                               // (not 5 default-constructed ints)
 * std::vector<int> v(5);        // Creates vector with 5 default ints
 */

struct WithBoth {
    // Normal constructor: takes two ints
    WithBoth(int x, int y) {
        std::cout << "    Normal constructor: (" << x << ", " << y << ")\n";
    }
    
    // Initializer-list constructor
    WithBoth(std::initializer_list<int> il) {
        std::cout << "    Initializer-list constructor: size " << il.size() << "\n";
    }
};

void demo_initializer_list_precedence() {
    std::cout << "=== INITIALIZER-LIST CONSTRUCTOR PRECEDENCE ===\n";
    
    std::cout << "  WithBoth w(1, 2):\n";
    WithBoth w(1, 2);  // Normal constructor
    
    std::cout << "  WithBoth w{1, 2}:\n";
    WithBoth w2{1, 2};  // Initializer-list constructor (even though normal would work!)
    
    std::cout << "  std::vector<int> v(5):\n";
    std::vector<int> v(5);  // 5 default-initialized ints
    std::cout << "    Size: " << v.size() << "\n";
    
    std::cout << "  std::vector<int> v{5}:\n";
    std::vector<int> v2{5};  // 1 element: 5 (not 5 elements!)
    std::cout << "    Size: " << v2.size() << ", element: " << *v2.begin() << "\n\n";
}

// ============================================================================
// PART 4: MOST VEXING PARSE AND THE BRACE SOLUTION
// ============================================================================

/*
 * THE PROBLEM: Parentheses () are used for both function calls AND initialization.
 * When ambiguous, the compiler MUST interpret as a function declaration.
 * 
 * Classic example:
 *   Widget w();    // Is this: create Widget object w?
 *                  // Or: declare function w returning Widget?
 *   ANSWER: It's a function declaration! (Most Vexing Parse)
 * 
 * THE SOLUTION: Use braces {} instead. Unambiguous.
 *   Widget w{};    // Definitely creates an object
 * 
 * Another example:
 *   std::vector<int> v(std::istream_iterator<int>(ifs), std::istream_iterator<int>());
 *   // Parsed as: declare function v returning vector<int>
 *   //            taking two function pointers as parameters
 * 
 * Fix:
 *   std::vector<int> v{std::istream_iterator<int>(ifs), std::istream_iterator<int>()};
 *   // Clearly: initialize vector from two iterators
 */

struct Widget {
    Widget() {
        std::cout << "    Widget default constructor\n";
    }
    
    Widget(std::string name) {
        std::cout << "    Widget(string) constructor\n";
    }
};

void demo_most_vexing_parse() {
    std::cout << "=== MOST VEXING PARSE ===\n";
    
    std::cout << "  Widget w(); // Creates function declaration (vexing!)\n";
    // Widget w();  // This is a function declaration, not object creation!
    // w.some_method();  // ERROR: w is a function, not an object
    
    std::cout << "  Widget w{}; // Creates object (clear!)\n";
    Widget w{};  // Object created, default constructor called
    
    std::cout << "  Widget w(\"test\"); // Object creation (OK with parens + args)\n";
    Widget w2("test");  // OK: parens with arguments are unambiguous
    
    std::cout << "  Widget w{\"test\"}; // Also OK with braces\n";
    Widget w3{"test"};  // Also creates object
    
    std::cout << "\n";
}

// ============================================================================
// PART 5: HOW IMPLICIT CONVERSIONS WORK IN INITIALIZER LISTS
// ============================================================================

/*
 * KEY: Each element in an initializer list is copy-initialized.
 * Copy-initialization allows NON-NARROWING implicit conversions.
 * 
 * template<typename T>
 * void f(std::initializer_list<T> il);
 * 
 * f({1, 2, 3});          // T = int
 * f({1, 2.0, 3});        // ERROR: mixed types, can't deduce T
 * f({1.5, 2.5, 3.5});    // T = double
 * 
 * CRITICAL: Narrowing is NOT allowed
 * f({1.5, 2.5});         // ERROR: float to int is narrowing
 */

void print_ints(std::initializer_list<int> il) {
    std::cout << "    ints: ";
    for (int x : il) std::cout << x << " ";
    std::cout << "\n";
}

void print_doubles(std::initializer_list<double> il) {
    std::cout << "    doubles: ";
    for (double x : il) std::cout << x << " ";
    std::cout << "\n";
}

void demo_implicit_conversions() {
    std::cout << "=== IMPLICIT CONVERSIONS IN INITIALIZER LISTS ===\n";
    
    std::cout << "  print_ints({1, 2, 3}):\n";
    print_ints({1, 2, 3});  // All ints, OK
    
    std::cout << "  print_doubles({1, 2, 3}):\n";
    print_doubles({1, 2, 3});  // ints implicitly convert to double (widening, OK)
    
    // print_ints({1.5, 2.5});  // ERROR: narrowing not allowed
    std::cout << "  print_ints({1.5, 2.5}): COMPILER ERROR (narrowing)\n";
    
    // print_ints({1, 2, 3.5});  // ERROR: mixed types after conversion
    std::cout << "  print_ints({1, 2, 3.5}): COMPILER ERROR (narrowing)\n\n";
}

// ============================================================================
// PART 6: AUTO AND INITIALIZER LISTS
// ============================================================================

/*
 * SPECIAL RULE: When auto is deduced from a braced initializer, it becomes
 * std::initializer_list<T>, NOT just the element type.
 * 
 * auto x = {1, 2, 3};      // x: std::initializer_list<int>
 * auto x = 5;              // x: int
 * 
 * This is why template<typename T> f(T) can't deduce from braced initializers.
 * auto deduces to initializer_list, but T doesn't match initializer_list.
 */

void demo_auto_and_initializer_list() {
    std::cout << "=== AUTO AND INITIALIZER LISTS ===\n";
    
    auto x = {1, 2, 3};  // x: std::initializer_list<int>
    std::cout << "  auto x = {1, 2, 3}; → std::initializer_list<int>\n";
    std::cout << "    size: " << x.size() << "\n";
    
    auto y = 5;  // y: int
    std::cout << "  auto y = 5; → int\n";
    std::cout << "    value: " << y << "\n";
    
    auto z = {5.0};  // z: std::initializer_list<double>
    std::cout << "  auto z = {5.0}; → std::initializer_list<double>\n";
    std::cout << "    size: " << z.size() << ", value: " << *z.begin() << "\n\n";
}

// ============================================================================
// PART 7: AGGREGATE INITIALIZATION AND INITIALIZER LISTS
// ============================================================================

/*
 * Aggregates (plain structs, arrays) can be initialized from braces directly.
 * Non-aggregates prefer initializer-list constructors.
 * 
 * struct Agg {
 *     int x, y;
 * };
 * Agg a{1, 2};  // Direct aggregate initialization
 * 
 * struct NonAgg {
 *     int x, y;
 *     NonAgg(int, int);
 * };
 * NonAgg na{1, 2};  // Calls constructor, not aggregate init
 */

struct Aggregate {
    int x, y;
    // No constructors; this is an aggregate
};

struct NonAggregate {
    int x, y;
    
    NonAggregate(int a, int b) : x(a), y(b) {
        std::cout << "    NonAggregate constructor\n";
    }
    
    NonAggregate(std::initializer_list<int> il) {
        std::cout << "    NonAggregate initializer-list constructor\n";
    }
};

void demo_aggregates() {
    std::cout << "=== AGGREGATE INITIALIZATION ===\n";
    
    std::cout << "  Aggregate agg{1, 2}; // Direct init\n";
    Aggregate agg{1, 2};
    std::cout << "    x=" << agg.x << ", y=" << agg.y << "\n";
    
    std::cout << "  NonAggregate na{1, 2}; // Initializer-list ctor preferred\n";
    NonAggregate na{1, 2};
    
    std::cout << "  NonAggregate na(1, 2); // Normal ctor\n";
    NonAggregate na2(1, 2);
    
    std::cout << "\n";
}

// ============================================================================
// PART 8: LIFETIME AND DANGLING REFERENCES
// ============================================================================

/*
 * GOTCHA: The backing array is a temporary.
 * If you store a reference to std::initializer_list, the backing array
 * can be destroyed while your reference is still alive!
 * 
 * std::initializer_list<int> get_list() {
 *     return {1, 2, 3};  // ERROR: backing array destroyed at return
 * }
 * 
 * std::initializer_list<int> il = get_list();
 * il[0];  // Undefined behavior: dangling reference
 */

// BAD (commented out to avoid undefined behavior)
/*
std::initializer_list<int> bad_get_list() {
    return {1, 2, 3};  // Backing array destroyed!
}
*/

// GOOD
std::vector<int> good_get_list() {
    return {1, 2, 3};  // Vector owns the data
}

void demo_lifetime() {
    std::cout << "=== INITIALIZER_LIST LIFETIME ===\n";
    
    std::cout << "  Storing initializer_list is dangerous:\n";
    std::cout << "    Backing array is temporary\n";
    std::cout << "    Reference becomes dangling\n";
    
    std::cout << "  Better: use vector or copy data\n";
    std::vector<int> v = good_get_list();
    std::cout << "    Vector safely owns: ";
    for (int x : v) std::cout << x << " ";
    std::cout << "\n\n";
}

// ============================================================================
// PART 9: BRACED INITIALIZERS AND TEMPLATE DEDUCTION—THE CRITICAL NUANCE
// ============================================================================

/*
 * CORE RULE: Braced initializers {} do NOT participate in template argument
 * deduction for by-value template parameters.
 * 
 * WHY THIS RULE EXISTS:
 * - Braced initializers can represent many types (scalars, arrays, containers)
 * - Compiler can't determine a single T from {1, 2, 3}
 * - Is it std::initializer_list<int>? std::vector<int>? A container?
 * - The syntax is ambiguous for deduction
 * 
 * SOLUTION: Use std::initializer_list<T> explicitly in the signature.
 * Then T is deduced as the element type.
 * 
 * EXCEPTION: auto deduction has a special rule.
 * auto x = {1, 2, 3};  → x: std::initializer_list<int> (special)
 * 
 * This special rule only applies to auto, not to template parameters.
 */

template<typename T>
void generic_by_value(T x) {
    std::cout << "    Generic by-value parameter\n";
}

template<typename T>
void generic_initializer_list(std::initializer_list<T> il) {
    std::cout << "    std::initializer_list<T> parameter\n";
    std::cout << "    T = int, size: " << il.size() << "\n";
}

void demo_braced_and_deduction() {
    std::cout << "=== BRACED INITIALIZERS AND TEMPLATE DEDUCTION ===\n";
    
    std::cout << "\n1. By-value parameter (T):\n";
    // generic_by_value({1, 2, 3});  // ERROR: cannot deduce T from braces
    std::cout << "  generic_by_value({1, 2, 3}); → COMPILER ERROR\n";
    std::cout << "  Reason: Ambiguous - could be initializer_list<int>,\n";
    std::cout << "          vector<int>, int[], or something else?\n";
    
    std::cout << "\n2. Explicit std::initializer_list<T> parameter:\n";
    generic_initializer_list({1, 2, 3});  // OK: T deduced as int
    std::cout << "  Works: Compiler knows to deduce element type\n";
    
    std::cout << "\n3. Special case: auto deduction (NOT template parameter):\n";
    auto il = {1, 2, 3};  // OK: auto has special rule
    std::cout << "  auto il = {1, 2, 3}; → std::initializer_list<int>\n";
    std::cout << "  (Special rule for auto, doesn't apply to template params)\n";
    
    std::cout << "\n";
}

// ============================================================================
// PART 10: WHY THIS DESIGN? REASONS BEHIND THE RULE
// ============================================================================

/*
 * WHY BRACED INITIALIZERS DON'T DEDUCE FOR TEMPLATE PARAMETERS:
 * 
 * 1. AMBIGUITY PROBLEM:
 *    f({1, 2, 3}) could mean:
 *    - T = std::initializer_list<int>
 *    - T = std::vector<int> (if implicitly convertible)
 *    - T = int[] (if T can be array type)
 *    - T = some other container?
 *    Which T should the compiler choose? No single answer!
 * 
 * 2. CONTEXT-DEPENDENCE:
 *    Different functions need different interpretations:
 *    - sum({1,2,3}) → should T be initializer_list<int>? int[]?
 *    - print({1,2,3}) → maybe something else?
 *    - transform({1,2,3}) → yet another interpretation?
 *    The "right" T depends on function semantics.
 * 
 * 3. CONSISTENCY WITH C++03:
 *    Template deduction rules were established before C++11.
 *    Braced initializers are C++11.
 *    Changing deduction rules would break backward compatibility.
 * 
 * 4. EXPLICIT IS BETTER THAN IMPLICIT:
 *    Requiring std::initializer_list<T> in the signature makes intent
 *    crystal clear: "this function accepts a braced initializer list."
 *    Implicit deduction would hide this semantic information.
 * 
 * 5. DIFFERENCE FROM AUTO:
 *    auto x = {1, 2, 3};  has special-case deduction.
 *    This is OK in variable declaration (less ambiguous context).
 *    But template parameters in functions need explicit intent.
 */

void demo_why_the_rule() {
    std::cout << "=== WHY THE RULE EXISTS ===\n";
    
    std::cout << "\nThe Ambiguity Problem:\n";
    std::cout << "  What should T be in f({1, 2, 3})?\n";
    std::cout << "  • initializer_list<int>? vector<int>? array? something else?\n";
    std::cout << "  • Compiler can't guess!\n";
    
    std::cout << "\nContext-Dependent Semantics:\n";
    std::cout << "  • sum({1,2,3}) might want one type\n";
    std::cout << "  • print({1,2,3}) might want a different type\n";
    std::cout << "  • Function signature should be explicit\n";
    
    std::cout << "\nThe Solution:\n";
    std::cout << "  • f(std::initializer_list<T>) - explicit, clear\n";
    std::cout << "  • f(std::vector<T>) - explicit, clear\n";
    std::cout << "  • f(T) - should NOT accept braces (ambiguous)\n";
    
    std::cout << "\nException: auto in variable declaration\n";
    std::cout << "  • auto x = {1, 2, 3}; deduces initializer_list<int>\n";
    std::cout << "  • Less ambiguous (no function semantics to worry about)\n\n";
}

// ============================================================================
// PART 11: THE STANDARD LIBRARY PATTERN
// ============================================================================

/*
 * Standard library containers use a deliberate pattern:
 * They provide MULTIPLE constructors for different use cases.
 * 
 * std::vector<T> (simplified):
 *   - vector(size_t count, const T& value);     // Create N copies
 *   - vector(InputIt first, InputIt last);       // From iterators
 *   - vector(std::initializer_list<T> ilist);    // From braces (explicit!)
 * 
 * This allows:
 *   std::vector<int> v1(5);           // 5 default ints
 *   std::vector<int> v2{5};           // 1 element: 5
 *   std::vector<int> v3{1, 2, 3};     // 3 elements
 * 
 * KEY POINT: Braced syntax ONLY works because there's an explicit
 * constructor that takes std::initializer_list<T>.
 * There's no implicit magic or deduction.
 * This is intentional design: be explicit about intent.
 */

struct CustomContainer {
    std::vector<int> data;
    
    // Constructor 1: size-based (like vector)
    CustomContainer(int size) : data(size) {
        std::cout << "    CustomContainer(int): " << size << " elements\n";
    }
    
    // Constructor 2: initializer_list (REQUIRED for {} syntax)
    CustomContainer(std::initializer_list<int> il) : data(il) {
        std::cout << "    CustomContainer(initializer_list): " 
                  << il.size() << " elements\n";
    }
};

void demo_standard_library_pattern() {
    std::cout << "=== STANDARD LIBRARY PATTERN ===\n";
    
    std::cout << "\n1. Size-based construction:\n";
    CustomContainer c1(5);
    
    std::cout << "\n2. Brace construction (requires explicit ctor):\n";
    CustomContainer c2{1, 2, 3};
    
    std::cout << "\nKey insight:\n";
    std::cout << "  - {} syntax works BECAUSE of explicit std::initializer_list ctor\n";
    std::cout << "  - No implicit deduction or magic\n";
    std::cout << "  - If you omit the ctor, {} won't work\n";
    std::cout << "  - This is intentional: explicit design\n\n";
}

// ============================================================================
// PART 12: COPY SEMANTICS OF initializer_list

/*
 * IMPORTANT: Copying std::initializer_list is shallow (reference semantics).
 * Both copies refer to the same backing array.
 * 
 * std::initializer_list<int> il1{1, 2, 3};
 * std::initializer_list<int> il2 = il1;  // il2 refers to same array
 * 
 * il1.size() == il2.size() == 3;
 * il1[0] == il2[0];
 * il1.begin() == il2.begin();  // Same array!
 */

void demo_copy_semantics() {
    std::cout << "=== COPY SEMANTICS (REFERENCE) ===\n";
    
    std::initializer_list<int> il1 = {1, 2, 3};
    std::initializer_list<int> il2 = il1;  // Shallow copy
    
    std::cout << "  il1.begin() == il2.begin(): "
              << (il1.begin() == il2.begin() ? "true" : "false") << "\n";
    std::cout << "  il1[0] == il2[0]: "
              << (il1.begin()[0] == il2.begin()[0] ? "true" : "false") << "\n";
    
    std::cout << "  il1 and il2 refer to the SAME backing array\n\n";
}

// ============================================================================
// MAIN
// ============================================================================

int main() {
    std::cout << "\n"
              << "╔════════════════════════════════════════════════════╗\n"
              << "║  INITIALIZER_LIST & UNIFORM INITIALIZATION         ║\n"
              << "╚════════════════════════════════════════════════════╝\n\n";
    
    demo_what_is_initializer_list();
    demo_narrowing();
    demo_initializer_list_precedence();
    demo_most_vexing_parse();
    demo_implicit_conversions();
    demo_auto_and_initializer_list();
    demo_aggregates();
    demo_braced_and_deduction();
    demo_why_the_rule();
    demo_standard_library_pattern();
    demo_lifetime();
    demo_copy_semantics();
    
    std::cout << "╔════════════════════════════════════════════════════╗\n"
              << "║          ALL EXAMPLES COMPLETED                   ║\n"
              << "╚════════════════════════════════════════════════════╝\n\n";
    
    return 0;
}

/*
 * SUMMARY:
 * 
 * std::initializer_list:
 * - Lightweight proxy (not a container)
 * - References backing array of const T
 * - Copy = reference semantics (both point to same array)
 * - Elements copy-initialized (non-narrowing conversions applied)
 * 
 * Uniform initialization {}:
 * - Prevents most vexing parse
 * - Prevents narrowing conversions (ERROR vs WARNING)
 * - Prefers initializer-list constructors
 * - Works with aggregates and non-aggregates
 * 
 * Most vexing parse:
 * - Widget w();  → function declaration (not object!)
 * - Widget w{}; → object creation (clear)
 * 
 * Narrowing conversions:
 * - float to int (5.7 → 5)
 * - Allowed in () with warnings
 * - Forbidden in {} (compiler error)
 * - Exception: constexpr that fits exactly is OK
 * 
 * Initializer-list constructors:
 * - Take precedence in {} syntax
 * - std::vector{5} is 1 element, not 5 elements
 * - std::vector(5) is 5 elements
 * 
 * Auto deduction:
 * - auto x = {1, 2, 3}; → std::initializer_list<int>
 * - auto x = 5; → int
 * 
 * Implicit conversions:
 * - Each element copy-initialized
 * - Non-narrowing conversions allowed
 * - All elements must convert to same type
 * 
 * *** CRITICAL: Braced initializers and template deduction ***
 * - f(T) with {1,2,3} → CANNOT DEDUCE (ERROR)
 * - f(std::initializer_list<T>) with {1,2,3} → deduces T=int (works)
 * 
 * WHY BRACES DON'T DEDUCE FOR TEMPLATE PARAMETERS:
 * - {1,2,3} is ambiguous: initializer_list<int>? vector<int>? int[]?
 * - Compiler can't determine single T without explicit type
 * - Different functions have different semantic needs
 * - Explicit intent is better than implicit magic
 * - This is intentional C++ design
 * 
 * THE SOLUTION:
 * - Use std::initializer_list<T> in function signature (explicit)
 * - Then {} syntax automatically works
 * - This is how std::vector, std::array, etc. are designed
 * - No magic; explicit constructors enable {} syntax
 * 
 * EXCEPTION: auto has special rule (variable declaration context)
 * - auto x = {1, 2, 3}; → std::initializer_list<int> (special)
 * - Does NOT apply to template parameters
 * 
 * Lifetime:
 * - Backing array is temporary
 * - Don't return initializer_list (dangling reference)
 * - Copy data to vector if you need lifetime extension
 */