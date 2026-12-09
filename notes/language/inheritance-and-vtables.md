# [deep] Inheritance and vtables

> Inheritance says: defer choosing the function pointer to runtime. For that to work, everyone must agree on an ABI for laying out derived classes and for the tables that hold the metadata used in the runtime lookup.

Authoritative source: GCC and Clang follow the [Itanium C++ ABI](https://itanium-cxx-abi.github.io/cxx-abi/abi.html) (`itanium-cxx-abi.pdf` in the repo root). Code: [`code/inheritance.cpp`](../../code/inheritance.cpp), [`code/polymorphism/`](../../code/polymorphism).

Terms: virtual dispatch, vtables, casts, thunks.

## Basics

Calling a specific base constructor:

```cpp
class Derived : public Base {
    int der;
public:
    Derived(int der, int bs) : Base(bs), der(der) {}
};
```

### Access specifiers

```cpp
class Base {
public:
    int m_public {};    // anybody
protected:
    int m_protected {}; // Base members, friends, derived classes
private:
    int m_private {};   // Base members and friends only
};

class Derived : public Base {
public:
    Derived() {
        m_public = 1;    // ok
        m_protected = 2; // ok
        m_private = 3;   // error
    }
};

int main() {
    Base base;
    base.m_public = 1;    // ok
    base.m_protected = 2; // error
    base.m_private = 3;   // error
}
```

How base members appear in the derived class:

| In base | `public` inheritance | `protected` inheritance | `private` inheritance |
| --- | --- | --- | --- |
| public | public | protected | private |
| protected | protected | protected | private |
| private | inaccessible | inaccessible | inaccessible |

## Three kinds of inheritance

1. **Single inheritance.** One parent. Offset-to-top is 0, no vbase offsets, no thunks.
2. **Multiple non-virtual inheritance.**
   - Layout is still static.
   - Offset-to-top is 0 in the primary vtable and `-S1`, `-S1-S2`, ... in the secondary vtables.
   - No vbase offsets.
   - **Non-virtual thunks are needed**: an override called through a secondary base pointer must adjust `this` by a fixed offset before entering the derived function.
3. **Virtual inheritance** (`class A : virtual public B`).
   - Says "do not embed `B` at a fixed place in `A`'s layout; put the shared `B` at the end of the complete object".
   - Solves the diamond: `B` and `C` inherit `A`, `D` inherits `B` and `C`. Normally `D` has two `A`s. With `class B : virtual public A` and `class C : virtual public A`, `D` has one `A`, at the end.
   - Needs **vbase offsets** in the `B-in-D` and `C-in-D` vtables. Where `A` sits relative to `B` depends on the complete type, so it is read at runtime (typically from `vptr[-3]`).
   - Needs **virtual thunks**: going from `A*` to `D*` has no fixed offset, so the thunk reads the adjustment from the vtable at runtime.

## Generic vtable layout

```text
MEMORY DIRECTION        VTABLE SECTION / COMPONENT            DESCRIPTION
==========================================================================================
   Lower Address
        ▲         [ -N * 8 ]  Virtual Base Offset (vbase_N)   Distance to Nth virtual base
for diamonds      [   ...  ]  ...
        │         [  -24   ]  Virtual Base Offset (vbase_1)   Distance to 1st virtual base
        │        -------------------------------------------------------------------------
  for upcasts     [  -16   ]  Offset-to-Top                   Distance to start of complete object
        │        -------------------------------------------------------------------------
        │         [   -8   ]  RTTI Pointer                    Address of std::type_info
        │        =========================================================================
 vptr points -->  [    0   ]  Virtual Function 0 / Thunk
        │        -------------------------------------------------------------------------
        │         [   +8   ]  Virtual Function 1 / Thunk
        │         [   ...  ]  ...
        ▼         [ +M * 8 ]  Virtual Function M
   Higher Address
```

### Offset-to-top, worked example

`class Circle : public Shape, public Ball`:

```text
Circle object layout
0    vptr (Shape-in-Circle, primary)
8    Shape::id         (4 bytes padding follow)
16   Shape::scale
24   Shape::tail
28   4 bytes padding
32   vptr (Ball-in-Circle, secondary)
...  Ball's non-static members, say up to 48
48   Circle::tag       (7 bytes padding follow)
56   Circle::radius
```

The second vptr points 16 bytes into the **Ball-in-Circle secondary vtable**:

```text
          +---------------------------------+
-16 bytes |        Offset-to-Top (-32)      |
          +---------------------------------+
-8 bytes  |          RTTI Pointer           |
          +---------------------------------+ <--- the vptr in the object
0 bytes   |    &Circle::ball_f (Function 0) |      points here
          +---------------------------------+
+8 bytes  |    &Circle::ball_g (Function 1) |
          +---------------------------------+
```

`static_cast<Circle*>(ball_ptr)` compiles to a constant adjustment, e.g. `lea rax, [rcx - 32]` (plus a null check). The same 32 is stored in offset-to-top, but `static_cast` does not read it at runtime; `dynamic_cast<void*>` does.

## Which cast when

- **`reinterpret_cast`**: same bits, new type. No adjustment.
- **`static_cast`**: only when the offset is known at compile time.
  - Upcasts, always.
  - Downcasts from a non-virtual base when you know the real type. The compiler knows where `Base` sits in `Derived`, so it knows the reverse.
  - Catastrophic if the object is really a `Derived2` whose `Base` offset differs: the compiler trusts you and applies the `Derived` offset.
  - Not allowed from a virtual base.
- **`dynamic_cast`**: runtime downcasts and cross-casts on polymorphic types.
  - You hold a `Shape*` and do not know if it is a `Circle` or a `Square`: `dynamic_cast<Circle*>` gives the pointer or `nullptr`.
  - Cross-casts in a diamond: go to the complete object (offset-to-top), search its RTTI inheritance graph, then cast up to the target.

## Kinds of vtables

1. **Primary vtable**: shared by the complete class and its primary (first) base.
2. **Secondary vtable**: one per non-primary base subobject.
3. **Construction vtable**: used while a base subobject with virtual bases is being constructed, so virtual calls dispatch to the base's versions and vbase offsets match the partial object. After construction the vptr is switched to the `base-in-derived` vtable.
4. **VTT (virtual table table)**: an array of vtable pointers, including construction vtables, passed to base-object constructors of classes with virtual bases so each one installs the right vptrs.

## Thunks

A virtual call through a base pointer must reach the derived override with `this` pointing at the derived object. A **thunk** adjusts `this` and then jumps to the real function.

- **Non-virtual thunk**: fixed adjustment, known at compile time (multiple inheritance).
- **Virtual thunk**: the override belongs to a class that reaches the base virtually, so the adjustment is read from the vtable at runtime.

### Why not use non-virtual thunks for virtual bases?

Virtual inheritance says: defer the *layout* of base subobjects to runtime too. To fit the existing ABI, the lookup of the adjustment itself becomes a runtime step. Fixed thunks would need one per (complete class, virtual base, overridden function) triple, causing code bloat and going against the point of virtual inheritance.

## Destructor variants

Make destructors of polymorphic bases `virtual`, always.

The compiler emits up to three destructors:

1. **D2, base object destructor**: runs the body, destroys members in reverse order, destroys non-virtual bases in reverse order. Leaves virtual bases to the caller.
2. **D1, complete object destructor**: D2 plus destroying virtual bases. Used for stack objects.
3. **D0, deleting destructor**: D1 plus `operator delete`. Used for `delete p`.

Without virtual bases, D1 and D2 do the same thing, so GCC and Clang emit one and alias the other. That is why the Clang vtable below lists `[base object destructor]` in the slot where the ABI puts D1.

## Example: single inheritance

[Godbolt link](https://godbolt.org/#z:OYLghAFBqd5QCxAYwPYBMCmBRdBLAF1QCcAaPECAMzwBtMA7AQwFtMQByARg9KtQYEAysib0QXACx8BBAKoBnTAAUAHpwAMvAFYTStJg1DIApACYAQuYukl9ZATwDKjdAGFUtAK4sGIAMwAbKSuADJ4DJgAcj4ARpjEIACcpAAOqAqETgwe3r4BwemZjgLhkTEs8YkpdpgO2UIETMQEuT5%2BQbaY9iUMjc0EZdFxCcm2TS1t%2BZ0KE4MRw5WjSQCUtqhexMjsHOb%2BEcjeWADUJv5uTrPEmKxn2CYaAIJ7B0eYp%2BdsLCQAnncPzyeVy8DmOQgQTFS7xMAHYrE9jojjhECMj0B8ACLHLhneGPJHHdAbWL0Y4KUSks5YswAOg0uIBBJRxyadExx3p/jxjKRADc8C0vGJCcTSfQjAQEBAVsc0AxZqc4TyCYjZugQCgNqizm4daczGZwZD2CBxcBJSYAKxuBjmMwMhEqxHXAibBgcukO/FI2EYgHK478wXColeEnvZo3aWygQK2F4p2qgjqzVebXnPV2o1QjWRphWm12r2J44ut0ezkJn0wv1PANB13CgB%2B2cw0aphMwVCYXloBC9voHQIIxBBqIuW1JIGOqTDtDwyDBEKhiqriOQEOILKYwHZYA4bn3xaRofDpaY%2BC8CnZXA0nq5/sdiNPYsY5qlMrlCtQvISxDwJzxgGBJqhqaBph8urnPqZgTocJpmha1q2gax5OmWxDumYxwAFTHP4NJSLh56XgoaGKrWgLes%2BooRtcTDRl%2BqI/n%2BAHQkqT4qqBqbplBbgwXB4ggHmBYofaD6cQSGHugRRF4cQF54FexEKaR5GDnWnENkKtCBqgAEzv%2BgiMbG2ocdRXHJmBWqQZmBqCSaqRGf2yFFhJFkac8NZDo8vL6eiFK0AA%2BohUpMUuxp4QoMpAZxCgALR3KF0oDt5mm%2Bf5spiMFeYQOFrZRTF5kgYl/jYLlKypZRALMiwTARO2xVIg5so%2BQSBUzuy5iBKY7kBoFIVvpKECpJV7kEgNuWjW1SKpKV2Ctrm9EpVySIAPRrcc/BbO8sRMEogYJJkAj9TSTkoit3I1hway0Jwlq8H4HBaKQqCcLqljWGSGw7fq/g8KQBCaDdawANYgJIgQ0paZgABxJBolpJP4CMaAaXCWvonCSI9wOvZwvAKCAGiA8DaxwLASBoCwqR0Ak5CUNTtP0IkhyGMA6MkzQfZHZQsR47EETND8nAA4LzDED8ADysTaHUQPcLw1NsIIUsMLQIvPbwWCxF4wBuNlROK6QWB1UY4haybAry3gv5Gy9mCqHUaY7ADKLdHj86xApkseFgeMjngLCi7wv7ELEGSYBimBm8A85GGTfAGMACgAGp4JgADuUtQk9AP8IIIhiOwUgyIIigqOolu6Fw%2Bjsyg1jWPoeCxETkBrKgqS9Eb8VqlSpifZYZj%2BMc8VSxoo9UAwqDxRE8eYLwLHEP%2BWBt9KXQ9NkLgMO4njtHoYQLBUVQSJIMJpBkWQCFMfi10UV8MEMx%2BjFI5%2B1PUAj9JMe/5LX7%2B9F/eY5QRiJFfuMAYN89CzAGE/EBp8YRrAUD9bYEhbr3VxpbN6HBjiqFhoEeKgRJCygMEYY4BpCJ0mOBAXAhASB/S4CsXgCstArDBiAS0BEz63iSJIDQgQNBJCSDCGEKQ7ocBxqQJ6L0sGE2JqTLWrCsYcDMBg6RBN5EsLWGHY6fhJBAA%3D). Compiled with x86-64 Clang 22.1.0, `-std=c++23 -O0 -fno-inline`.

```cpp
#include <iostream>
#include <memory>

struct Shape {
    int id = 1;
    double scale = 2.0;
    int tail = 0;

    virtual double length() const { std::cout << "Shape::length\n"; return 0.0; }
    virtual double area() const   { std::cout << "Shape::area\n";   return 0.0; }
    virtual ~Shape() = default;
};

struct Circle : public Shape {
    char tag = 'C';
    double radius = 10.0;

    double length() const override { std::cout << "Circle::length\n"; return 2 * 3.14 * radius; }
    double area() const override   { std::cout << "Circle::area\n";   return 3.14 * radius * radius; }
    virtual void print() const     { std::cout << "Circle::print\n"; }
};

void call_length(const Shape* s) { s->length(); }
void call_area(const Shape* s)   { s->area(); }

int main() {
    Circle c;
    Shape* p = &c;
    call_length(p);
    call_area(p);
    p->Shape::area();   // force the base version (no virtual dispatch)
    c.print();
}
```

### Constructors

```nasm
Shape::Shape() [base object constructor]:
        push    rbp
        mov     rbp, rsp
        mov     qword ptr [rbp - 8], rdi      ; rdi = storage being constructed
        mov     rax, qword ptr [rbp - 8]
        lea     rcx, [rip + vtable for Shape]
        add     rcx, 16                       ; skip offset-to-top and RTTI (layout above)
        mov     qword ptr [rax], rcx          ; offset 0: vptr
        mov     dword ptr [rax + 8], 1        ; offset 8: id
        movsd   xmm0, qword ptr [rip + .LCPI6_0]
        movsd   qword ptr [rax + 16], xmm0    ; offset 16: scale
        mov     dword ptr [rax + 24], 0       ; offset 24: tail
        pop     rbp
        ret
```

`sizeof(Shape) == 32`, but `dsize` (size without tail padding) is 28. The Itanium ABI lets a derived class place members in a base's tail padding, which matters here:

```nasm
Circle::Circle() [base object constructor]:
        push    rbp
        mov     rbp, rsp
        sub     rsp, 16                       ; keep rsp 16-byte aligned for the call
        mov     qword ptr [rbp - 8], rdi
        mov     rdi, qword ptr [rbp - 8]
        mov     qword ptr [rbp - 16], rdi
        call    Shape::Shape() [base object constructor] ; construct the base at offset 0
        mov     rax, qword ptr [rbp - 16]
        lea     rcx, [rip + vtable for Circle]
        add     rcx, 16
        mov     qword ptr [rax], rcx          ; overwrite with Circle's vptr
        mov     byte ptr [rax + 28], 67       ; tag at offset 28 = dsize(Shape), in Shape's tail padding
        movsd   xmm0, qword ptr [rip + .LCPI3_0]
        movsd   qword ptr [rax + 32], xmm0    ; radius at 32, sizeof(Circle) = 40
        add     rsp, 16
        pop     rbp
        ret
```

### Vtables and RTTI

```nasm
vtable for Circle:
        .quad   0                        ; offset-to-top
        .quad   typeinfo for Circle
        .quad   Circle::length() const
        .quad   Circle::area() const
        .quad   Circle::~Circle() [base object destructor]   ; D1 slot, aliased to D2
        .quad   Circle::~Circle() [deleting destructor]      ; D0
        .quad   Circle::print() const    ; new virtuals are appended

typeinfo for Circle:
        .quad   vtable for __cxxabiv1::__si_class_type_info+16   ; si = single inheritance
        .quad   typeinfo name for Circle
        .quad   typeinfo for Shape                               ; parent link, walked by dynamic_cast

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
