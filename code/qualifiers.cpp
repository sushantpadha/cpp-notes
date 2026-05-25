// ===== THE QUALIFIERS =====

// ===== const =====
const int x = 5;              // variable: cannot modify
const int* p = &x;            // ptr to const: cannot modify *p
int* const p2 = &x;           // const ptr: cannot modify p2
const int* const p3 = &x;     // both

struct Foo {
    int x;
    void f() const {           // const member fn: cannot modify members
        x = 5;                 // ERROR
        // this is const Foo* inside here
    }
    int* get() const {         // can return non-const ptr to member — loophole
        return &x;             // compiles, caller can mutate through it
    }
};

const Foo foo;
foo.f();                       // ok — const obj can call const methods only
foo.g();                       // ERROR if g() is non-const

// mutable — escapes const
struct Bar {
    mutable int cache;         // modifiable even in const methods
    void f() const { cache = 5; }  // ok
};

// ===== volatile =====
volatile int reg = 0;          // tell compiler: this can change outside program flow
                               // do NOT cache in register, do NOT reorder, read every time
// use cases: memory-mapped hardware registers, signal handlers
// NOT sufficient for threading — use atomic for that
// volatile + const together: read-only hardware register
volatile const int STATUS = *(volatile const int*)0xDEAD;

// ===== noexcept =====
void f() noexcept { }          // guaranteed not to throw
void g() noexcept(false) { }   // may throw (default for most functions)
void h() noexcept(noexcept(f())) { }  // conditional: noexcept if f() is

// if noexcept function throws anyway: std::terminate() immediately
// no stack unwinding, no catch — instant death

// WHY IT MATTERS:
// vector reallocation: only uses move ctor if noexcept
// if not noexcept: falls back to copy ctor (safe but slow)
void move_ctor() noexcept;     // mark move ops noexcept — always

// noexcept is queryable:
static_assert(noexcept(f()));  // true
static_assert(!noexcept(g())); // true

// ===== virtual =====
struct Base {
    virtual void f();          // runtime dispatch via vtable
    virtual void g() = 0;      // pure virtual — must override, Base is abstract
    virtual ~Base() = default; // ALWAYS virtual dtor in polymorphic base
    void h();                  // non-virtual — static dispatch, no override possible
};

struct Derived : Base {
    void f() override;         // override — compiler checks signature matches
    void g() override;         // must implement pure virtual
    void f() final;            // cannot be overridden further
};

struct Leaf final : Base {     // entire class cannot be derived from
    void g() override;
};

// override without keyword — silent bug:
struct Bad : Base {
    void f(int);               // DIFFERENT signature — doesn't override Base::f()
                               // compiler won't warn without override keyword
    void f(int) override;      // ERROR — compiler catches it
};

// ===== explicit =====
struct Foo2 {
    explicit Foo2(int x) { }   // no implicit conversion
};
Foo2 f = 5;                    // ERROR — implicit conversion blocked
Foo2 f2(5);                    // ok — direct init
Foo2 f3 = Foo2(5);             // ok — explicit

// without explicit:
struct Bad2 {
    Bad2(int x) { }
};
Bad2 b = 5;                    // compiles — silent implicit conversion, often a bug

// ===== inline =====
inline void f() { }            // hint to inline + allows definition in header
                               // multiple TUs can include without ODR violation
                               // compiler ignores the hint freely
// in practice: put in header = implicit inline for templates/member fns

// ===== static (in class context) =====
struct S {
    static int count;          // shared across all instances, not per-object
    static void f() { }        // no this pointer
    static constexpr int N = 5; // compile-time constant in class
};

// ===== constexpr =====
constexpr int square(int x) { return x * x; }  // evaluated at compile time if possible
constexpr int val = square(5);  // 25 — zero runtime cost
int arr[square(3)];             // ok — constexpr usable as array size

// constexpr vs const:
const int x2 = rand();         // const: runtime value, immutable
constexpr int y = 5;           // constexpr: must be compile-time

// ===== [[nodiscard]] =====
[[nodiscard]] int compute() { return 42; }
compute();                     // WARNING — return value discarded
auto x3 = compute();           // ok

// ===== [[maybe_unused]] =====
[[maybe_unused]] int x4 = 5;   // suppress unused variable warning

// ===== HOW THEY INTERACT =====

// const + noexcept — common on getters
size_t size() const noexcept { return _size; }
// const: doesn't modify object. noexcept: won't throw. both independent.

// virtual + const
struct Base2 {
    virtual void f() const;    // const virtual — overrides must also be const
};
struct D : Base2 {
    void f() const override;   // must match const-ness
    void f() override;         // ERROR — different signature (non-const)
};

// virtual + noexcept
struct Base3 {
    virtual void f() noexcept;
};
struct D2 : Base3 {
    void f() noexcept override; // ok
    void f() override;          // ok — can WEAKEN noexcept guarantee in override
                                // base says noexcept, derived may throw
                                // caller holding Base3* assumes noexcept — UB if throws
                                // so: always match noexcept on overrides
};

// const + static — illegal on member fns
struct S2 {
    static void f() const { }  // ERROR — static has no this, const modifies this
};

// virtual + static — illegal
struct S3 {
    virtual static void f() { } // ERROR — static dispatch vs virtual dispatch: contradiction
};

// virtual + final + override together
struct Mid : Base {
    void f() override final;    // overrides Base::f AND prevents further override
};
md
// constexpr + noexcept — constexpr functions are implicitly noexcept in constexpr context
constexpr int f2(int x) noexcept { return x * 2; }  // explicit noexcept fine, good practice

// ===== QUICK REFERENCE: what modifies what =====
// const      — variable: immutable. member fn: no modify. ptr: two positions
// volatile   — variable/ptr: no optimization, re-read every access
// noexcept   — function: no throw guarantee. enables move in vector.
// virtual    — member fn: runtime dispatch. dtor: always in poly base
// override   — member fn: verify overrides base. use always.
// final      — fn: no further override. class: no derivation.
// explicit   — ctor/conversion: no implicit conversion
// constexpr  — compile-time evaluation
// mutable    — member: modifiable in const methods
// [[nodiscard]] — warn if return value ignored
// static     — member: shared, no this. local: persists across calls.