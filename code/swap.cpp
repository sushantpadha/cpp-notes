#include<bits/stdc++.h>
using namespace std;

namespace Sushant {

template <typename T>
void swap(T& a, T& b) noexcept {
    if (&a == &b) return;
    T tmp = move(a);
    a = move(b);
    b = move(tmp);
}

}

struct My
{
    uint16_t x;
    char y;
    alignas(8) int z;
};

// dangling ref
int& bad() {
    int x = 42;
    return x;
}

// NOT dangling coz lives in static storage
int& good() {
    static int x = 42;
    return (x);
}

// when would you return

int test1() {
    cout << "sizeof(My) = " << sizeof(My) << '\n';
    My a {1, 2, 3};
    My b {4, 5, 6};
    Sushant::swap(a, b);
    cout << a.x << ' ' << a.y << ' ' << a.z << '\n';
    cout << b.x << ' ' << b.y << ' ' << b.z << '\n';
    return 0;
}

int test2() {
    // should segfault
    int& y = bad();
    cout << y << '\n';
    y = 3;
    cout << y << '\n';
    return 0;
}

int test3() {
    int& y = good();
    cout << y << '\n';
    y = 3;
    cout << y << '\n';
    return 0;
}

int32_t main() {
    test3();
}