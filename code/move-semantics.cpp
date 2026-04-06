#include <bits/stdc++.h>
using namespace std;

struct A {
    int* x;

    A(int y) { x = new int(y); cout << "+ default " << *x << " @ " << this << " \n"; }

    A(const A& a) { x = new int(*a.x) ; cout << "C cp ctor " << *x << " @ " << this << " \n"; }

    A(A&& a) { x = new int(*a.x) ;
        // delete a.x;
        cout << "M mv ctor " << *x << " @ " << this << " \n"; }

    A& operator=(const A&) {
        cout << "CA copy assign\n";
        return *this;
    }

    A& operator=(A&&) {
        cout << "MA move assign\n";
        return *this;
    }

    ~A() { cout << "- desttor " << *x << " @ " << this << " \n"; delete x; }
};


void h(A& x) {
    cout << "A&\n";
    *x.x = 12;
}

void f(const A& x) {
    cout << "const A&\n";
}

void i(A x) {
    cout << "A\n";
    *x.x = 69;
}

int counter = 0;

void g(A&& x) {
    counter++;
    cout << "A&&\n";
    f(x);
    h(x);
    if (counter < 2) {
        // g(std::forward<A>(x));
    }
    counter = 0;
}

// will do (create temp - move to new - destroy temp) x3 then destroy the vector, each element in order
int test1() {
    vector<A> v;
    v.reserve(4); // try commenting this!

    for (int i = 0; i < 3; i++) {
        v.push_back(A(1));
    }
    return 0;
}

int test2() {
    A a{10};
    // g(a); // cant compile coz a is lvalue
    // g(std::move(a));     // binds, no move yet
    i(std::move(a));        // mov ctor is called to create temp obj
    g(A{14});
    return 0;
}

int test3() {
    A a{11};
    f(a);                // copy ctor
    f(std::move(a));     // move ctor
    
    A b = a;              // copy ctor
    A& e = a;
    const A& g = a;
    // A&& f = a;
    A d{a};               // copy ctor
    A c = std::move(a);   // move ctor
    return 0;
}

int main() {
    // test1();
    test2();
    // test3();
}