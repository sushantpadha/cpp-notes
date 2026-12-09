# [deep] inheritance

The whole concept of inheritance says, defer determining the function pointer to runtime. But for this, agree upon an ABI for structuring the inheriting classes and tables for storing relevant metadata to enable this runtime lookup.

- you can do this to call the specific `Base` constructor you wish to call.

```cpp
class Derived : public Base {
private:
	int der;
public:
	Derived(int der, int bs)
		: Base(bs), der(der)
	{
	}
}
```

- access specifiers

The 3 access specifiers

```cpp
class Base
{
public:
    int m_public {}; // can be accessed by anybody
protected:
    int m_protected {}; // can be accessed by Base members, friends, and derived classes
private:
    int m_private {}; // can only be accessed by Base members and friends (but not derived classes)
};

class Derived: public Base
{
public:
    Derived()
    {
        m_public = 1; // allowed: can access public base members from derived class
        m_protected = 2; // allowed: can access protected base members from derived class
        m_private = 3; // not allowed: can not access private base members from derived class
    }
};

int main()
{
    Base base;
    base.m_public = 1; // allowed: can access public members from outside class
    base.m_protected = 2; // not allowed: can not access protected members from outside class
    base.m_private = 3; // not allowed: can not access private members from outside class

    return 0;
}
```

1. Public inheritance

| **Access specifier in base class** | **Access specifier when inherited publicly** |
| --- | --- |
| Public | Public |
| Protected | Protected |
| Private | Inaccessible |

2. Protected

| **Access specifier in base class** | **Access specifier when inherited protectedly** |
| --- | --- |
| Public | Protected |
| Protected | Protected |
| Private | Inaccessible |

3. Private

| **Access specifier in base class** | **Access specifier when inherited privately** |
| --- | --- |
| Public | Private |
| Protected | Private |
| Private | Inaccessible |

---

### authoritative source:

**GCC/Clang use: [https://itanium-cxx-abi.github.io/cxx-abi/abi.html](https://itanium-cxx-abi.github.io/cxx-abi/abi.html)**

A bunch of random mostly informative set of comments on what inheritance is and how C++ (mostly the Itanium ABI) implements it.

---

Relevant terms: virtual dispatch | vtables | types of casts | thunks

Once there was inheritance… 3 types:

1. Vanilla inheritance
Single parent class. Offset to top = 0. No vbase offsets. No thunks. Bing chilling.
2. Multiple non-virtual inheritance
- Multiple parents but layout still static (no virtual inheritance).
- Offset to top = 0 for first, -S1, -S1-S2… for others’ vtables
- Still no vbase offsets
- Thunks needed YES - non-virtual (this-adjusting) thunks: an override called via a secondary base ptr must shift `this` by a fixed offset first
3. Virtual inheritance
- How? `class A : virtual public B`
- What? Essentially it says “do not embed B in A’s layout statically.. dynamically add it to the very end”
- Why? To solve diamond problem. Say B,C inherit from A and D inherits both B,C.
Typically D would have two copies of A (one in each B and C)
- To fix this, have `class B : virtual public A;` `class C: virtual public A`
- Now B,C, and even D, will have A at the very end.

- Now, need vbase offsets inside the `B-in-D` and `C-in-D` vtables
- Must be done at runtime! At compile time the pair `B*,A*` has does NOT map to a single offset so reading from `vptr[-3]` (typically) is necessary

- Now, need virtual thunks: Again `A* -> D*` does not name a unique offset hence need to read offset-to-top at runtime.

### Generic Vtable layout

```text
MEMORY DIRECTION        VTABLE SECTION / COMPONENT            DESCRIPTION
==========================================================================================
   Lower Address                                              
        ▲         [ -N * 8 ]  Virtual Base Offset (vbase_N)   Distance to Nth virtual base class
for diamond probs [   ...  ]  ...                             ...
        │         [  -24   ]  Virtual Base Offset (vbase_1)   Distance to 1st virtual base class
        │        -------------------------------------------------------------------------
   for upcasting  [  -16   ]  Offset-to-Top                   Distance to start of complete object
        │        -------------------------------------------------------------------------
        │         [   -8   ]  RTTI Pointer                    Address of std::type_info object
        │        =========================================================================
 vptr. always --> [    0   ]  Virtual Function 0 / Thunk   
        │        -------------------------------------------------------------------------
        │         [   +8   ]  Virtual Function 1 / Thunk      Second virtual function entry
        │         [   ...  ]  ...                             ...
        ▼         [ +M * 8 ]  Virtual Function M              Last virtual function entry
   Higher Address
```

#### Too verbose: offset to top

Say `class Circle : public Shape, public Ball` then it would look like

```text
Circle instance memory layout:
0    vptr_BaseShape
8    Shape::id (4 bytes padding follow
16   Shape::scale
24   Shape::tail
28   4 byte padding
32   vptr_BaseBall
... (Ball:: non static members say we end at 48) ...
48   Circle::tag (7 bytes padding follow)
56   Circle::radius
```

Here, the `vptr_BaseBall` will point to a vtable+16.. This is called the `BaseBall-in-Circle secondary vtable` . It looks like:

```text
                  VTABLE STRUCTURE
         +---------------------------------+
-16 bytes|        Offset-to-Top (-32)      |
         +---------------------------------+
-8 bytes |          RTTI Pointer           |
         +---------------------------------+ <--- The vptr inside your 
0 bytes  |    &Circle::ball_f (Function 0) |      object points HERE!
         +---------------------------------+
+8 bytes |    &Circle::ball_g (Function 1) |
         +---------------------------------+
```

Now, if you do a `static_cast<Circle*>(ptr_to_base_ball)` the compiler simply emits a constant adjustment: `lea rax, [rcx - 32]` (or `sub`, plus a null check) - not a load. And that 32 is stored in offset-to-top, though here its NOT read at runtime.

### Imp: Why we need dynamic_cast vs static_cast vs reinterpret_cast

- Reinterpret cast: literally just changes type. reinterprets the same bits.
- Static cast: only works when offsets are truly known at compile time
    - eg: upcasting **always** (Derived → Base)
    - eg: downcasting from non-virtually inherited base, where you know for sure what the type of superobject is… since Derived knows how far down Base lives, the converse is also true
    - Note that this is catastrophic if the ptrBase is actually a subobject of Derived2, where the Derived2→Base offset is different but since you did `static_cast<Derived*>` the compiler will trust your word and use the Derived→Base offset.
- Dynamic cast: whenever you need runtime/polymorphic downcasting/cross-casting
    - eg: **POLYMORPHISM!!!** you get Shape* but ydk if its Circle* or Sqaure* → `dynamic_cast<Circle*>` will return either the downcasted pointer OR `nullptr` if its actually a `Square*`
    - eg: think diamond case.. how would you cross-cast? dynamic_cast does it up downcast→search in inheritance graph of superobject→upcast.

### Aside: kinds of virtual tables

1. Primary Vtable: main vtable associated with final derived + its primary (first) base class
2. Secondary Vtable: vtable for any non-primary base class in a derived class
3. Construction Vtable: temporary, used during construction to as to call the base classes’ constructors properly without invoking derived overrides. After construction, vptr is changed to point to the derived (`base-in-derived` vtable) table.
4. Virtual Table Table (VTT): table of vptrs 🤯 (incl. the construction vtables) passed to the base-object ctors of classes with virtual bases, so each ctor installs the right vptrs for the partially built object.

### Defn: thunks

Virtual function calls need to call the derived override but the pointer on which you’re calling it might be of a base class.

WHAT TO DO? Downcast before calling so `this` is correctly configured to point to derived class.

HOW? Call a “thunk” that first shifts `this` by some offset then calls the function. For non-virtual cases thunk introduces a static/hardcoded offset. For virtual calls (a virtually inherited base class’s virtual function is being called) the offset CANNOT be known at compile time - **virtual thunks.** See further for why we cannot use non-virtual thunks here.

### What even is inheritance and why no non-virtual thunks for virtual base classes?

The whole concept of inheritance says, defer determining the function pointer to runtime. But for this, agree upon an ABI for structuring the inheriting classes and tables for storing relevant metadata to enable this runtime lookup.

Then, virtual inheritance says, defer the layout of inherited classes itself to runtime. So to make it work with the existing ABI, we make the act of doing the lookup itself a runtime action.

Non-virtual thunks for virtual base classes would necessitate making a different thunk for every set of `(derived class, virtually inherited base class, overriden function)` triple and leads to code bloat and most importantly goes against the principle of virtual inheritance itself.

### Destructor variants

**We need virtual destructors always!!!**

Compiler generates 3 destructor variants in increasing order of effect:

1. **D2 - base object destructor**: runs own destructor, destroys all members in reverse order, destroys all non-virtual base classes in reverse order. Assumes caller will handle deleting of virtual base classes.
2. **D1 - full object destructor**: D2 + delets virtual base classes - master dtor when object is stack allocated - ***omitted if you do NOT have virtual base classes?*** yes: no virtual bases → D1 == D2, so gcc/clang emit one and alias the other (thats why the vtable below shows `[base object destructor]` in the D1 slot)
3. **D0 - deleting destructor**: D1 + frees heap memory (`operator delete`) - master dtor when its heap alloc

## example on vanilla inheritance

[Link to godbolt for TS](https://godbolt.org/#z:OYLghAFBqd5QCxAYwPYBMCmBRdBLAF1QCcAaPECAMzwBtMA7AQwFtMQByARg9KtQYEAysib0QXACx8BBAKoBnTAAUAHpwAMvAFYTStJg1DIApACYAQuYukl9ZATwDKjdAGFUtAK4sGIAMwAbKSuADJ4DJgAcj4ARpjEIACcpAAOqAqETgwe3r4BwemZjgLhkTEs8YkpdpgO2UIETMQEuT5%2BQbaY9iUMjc0EZdFxCcm2TS1t%2BZ0KE4MRw5WjSQCUtqhexMjsHOb%2BEcjeWADUJv5uTrPEmKxn2CYaAIJ7B0eYp%2BdsLCQAnncPzyeVy8DmOQgQTFS7xMAHYrE9jojjhECMj0B8ACLHLhneGPJHHdAbWL0Y4KUSks5YswAOg0uIBBJRxyadExx3p/jxjKRADc8C0vGJCcTSfQjAQEBAVsc0AxZqc4TyCYjZugQCgNqizm4daczGZwZD2CBxcBJSYAKxuBjmMwMhEqxHXAibBgcukO/FI2EYgHK478wXColeEnvZo3aWygQK2F4p2qgjqzVebXnPV2o1QjWRphWm12r2J44ut0ezkJn0wv1PANB13CgB%2B2cw0aphMwVCYXloBC9voHQIIxBBqIuW1JIGOqTDtDwyDBEKhiqriOQEOILKYwHZYA4bn3xaRofDpaY%2BC8CnZXA0nq5/sdiNPYsY5qlMrlCtQvISxDwJzxgGBJqhqaBph8urnPqZgTocJpmha1q2gax5OmWxDumYxwAFTHP4NJSLh56XgoaGKrWgLes%2BooRtcTDRl%2BqI/n%2BAHQkqT4qqBqbplBbgwXB4ggHmBYofaD6cQSGHugRRF4cQF54FexEKaR5GDnWnENkKtCBqgAEzv%2BgiMbG2ocdRXHJmBWqQZmBqCSaqRGf2yFFhJFkac8NZDo8vL6eiFK0AA%2BohUpMUuxp4QoMpAZxCgALR3KF0oDt5mm%2Bf5spiMFeYQOFrZRTF5kgYl/jYLlKypZRALMiwTARO2xVIg5so%2BQSBUzuy5iBKY7kBoFIVvpKECpJV7kEgNuWjW1SKpKV2Ctrm9EpVySIAPRrcc/BbO8sRMEogYJJkAj9TSTkoit3I1hway0Jwlq8H4HBaKQqCcLqljWGSGw7fq/g8KQBCaDdawANYgJIgQ0paZgABxJBolpJP4CMaAaXCWvonCSI9wOvZwvAKCAGiA8DaxwLASBoCwqR0Ak5CUNTtP0IkhyGMA6MkzQfZHZQsR47EETND8nAA4LzDED8ADysTaHUQPcLw1NsIIUsMLQIvPbwWCxF4wBuNlROK6QWB1UY4haybAry3gv5Gy9mCqHUaY7ADKLdHj86xApkseFgeMjngLCi7wv7ELEGSYBimBm8A85GGTfAGMACgAGp4JgADuUtQk9AP8IIIhiOwUgyIIigqOolu6Fw%2Bjsyg1jWPoeCxETkBrKgqS9Eb8VqlSpifZYZj%2BMc8VSxoo9UAwqDxRE8eYLwLHEP%2BWBt9KXQ9NkLgMO4njtHoYQLBUVQSJIMJpBkWQCFMfi10UV8MEMx%2BjFI5%2B1PUAj9JMe/5LX7%2B9F/eY5QRiJFfuMAYN89CzAGE/EBp8YRrAUD9bYEhbr3VxpbN6HBjiqFhoEeKgRJCygMEYY4BpCJ0mOBAXAhASB/S4CsXgCstArDBiAS0BEz63iSJIDQgQNBJCSDCGEKQ7ocBxqQJ6L0sGE2JqTLWrCsYcDMBg6RBN5EsLWGHY6fhJBAA%3D)

Code compiled with `x86_64 clang 22.1.0` with `-std=c++23 -O0 -fno-inline`

```cpp
#include <iostream>
#include <memory>

struct Shape {
    int id = 1;
    double scale = 2.0;
    int tail = 0;

    virtual double length() const {
        std::cout << "Shape::length\n";
        return 0.0;
    }

    virtual double area() const {
        std::cout << "Shape::area\n";
        return 0.0;
    }

    virtual ~Shape() = default;
};

struct Circle : public Shape {
    char tag = 'C';
    double radius = 10.0;

    double length() const override {
        std::cout << "Circle::length\n";
        return 2 * 3.14 * radius;
    }

    double area() const override {
        std::cout << "Circle::area\n";
        return 3.14 * radius * radius;
    }

    virtual void print() const {
        std::cout << "Circle::print\n";
    }
};

void call_length(const Shape* s) {
    s->length();
}

void call_area(const Shape* s) {
    s->area();
}

int main() {
    Circle c;

    Shape* p = &c;

    call_length(p);
    call_area(p);

    p->Shape::area();   // force base version
    c.print();
}
```

## ctors

```nasm
Shape::Shape() [base object constructor]:
        push    rbp
        mov     rbp, rsp
        mov     qword ptr [rbp - 8], rdi      ; rdi=storage for constructing
        mov     rax, qword ptr [rbp - 8]
        lea     rcx, [rip + vtable for Shape] ; address to vtable
        add     rcx, 16                       ; see table layout below!
        mov     qword ptr [rax], rcx          ; offset=0->vptr
        mov     dword ptr [rax + 8], 1        ; offset=8->id
        movsd   xmm0, qword ptr [rip + .LCPI6_0]
        movsd   qword ptr [rax + 16], xmm0    ; offset=16->scale
        mov     dword ptr [rax + 24], 0       ; offset=24->tail
        pop     rbp
        ret
```

Note `sizeof == 32` but `dsize = sizeof - tail_padding = 28` → relevant for inheritance

```nasm
Circle::Circle() [base object constructor]:
        push    rbp
        mov     rbp, rsp
        sub     rsp, 16                       ; need stack%16==0 for call below
        mov     qword ptr [rbp - 8], rdi
        mov     rdi, qword ptr [rbp - 8]
        mov     qword ptr [rbp - 16], rdi
        call    Shape::Shape() [base object constructor] ; construct at offset=0
        mov     rax, qword ptr [rbp - 16]
        lea     rcx, [rip + vtable for Circle]
        add     rcx, 16
        mov     qword ptr [rax], rcx              ; ! override/replace with Circle's vptr
        mov     byte ptr [rax + 28], 67           ; ! offset=28=dsize!!! for char
        movsd   xmm0, qword ptr [rip + .LCPI3_0]
        movsd   qword ptr [rax + 32], xmm0        ; sizeof = 40
        add     rsp, 16
        pop     rbp
        ret
        
```

## vtable layouts

```nasm
vtable for Circle:
        .quad   0
        .quad   typeinfo for Circle
        .quad   Circle::length() const
        .quad   Circle::area() const
        .quad   Circle::~Circle() [base object destructor]
        .quad   Circle::~Circle() [deleting destructor]
        .quad   Circle::print() const

typeinfo for Circle:
        .quad   vtable for __cxxabiv1::__si_class_type_info+16
        .quad   typeinfo name for Circle
        .quad   typeinfo for Shape

typeinfo name for Circle:
        .asciz  "6Circle"

typeinfo for Shape:
        .quad   vtable for __cxxabiv1::__class_type_info+16
        .quad   typeinfo name for Shape

typeinfo name for Shape:
        .asciz  "5Shape"

vtable for Shape:
        .quad   0
        .quad   typeinfo for Shape
        .quad   Shape::length() const
        .quad   Shape::area() const
        .quad   Shape::~Shape() [base object destructor]
        .quad   Shape::~Shape() [deleting destructor]
```
