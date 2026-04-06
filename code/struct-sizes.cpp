#include<bits/stdc++.h>
using namespace std;

struct A {
    // 4 byte int
    // 4 byte pad
    // 8 byte ptr to vtable
    int a = 0;
    A() {
        cout << source_location::current().function_name() << '\n';
    }
    
    A(int a) : a(a) {
        cout << source_location::current().function_name() << '\n';
    }

    virtual ~A() {
        cout << source_location::current().function_name() << '\n';
    }
};

struct B : virtual A {
    int b = 12;
    B() : A(1){
        cout << source_location::current().function_name() << '\n';
    }
    
    ~B() {
        cout << source_location::current().function_name() << '\n';
    }
};

struct C : virtual A {
    int c = 123;
    C() : A(2) {
        cout << source_location::current().function_name() << '\n';
    }
    
    ~C() {
        cout << source_location::current().function_name() << '\n';
    }
};

struct D : virtual B, virtual C {
    D() : A(3) {
        cout << source_location::current().function_name() << '\n';
    }
    
    ~D() {
        cout << source_location::current().function_name() << '\n';
    }
};

int main() {
    // B b;
    cout << sizeof(A) << '\n';
    cout << sizeof(B) << '\n';
    cout << sizeof(D) << '\n';
    B b;
    D d;
    // cout << d.a << '\n';
    // cout << static_cast<A&>(d).a << '\n';
    static_cast<B&>(d) = b;
    cout << static_cast<B&>(d).a << '\n';
    cout << static_cast<C&>(d).a << '\n';


    return 0;
}