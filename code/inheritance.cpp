#include<bits/stdc++.h>
using namespace std;

struct A {
    int a = 0;
    A() {
        cout << source_location::current().function_name() << '\n';
    }
    
    A(int a) : a(a) {
        cout << source_location::current().function_name() << '\n';
    }

    ~A() {
        cout << source_location::current().function_name() << '\n';
    }
};

struct Deleter {
    void operator()(A* a) {
        cout << "deleting\n";
        delete a;
    }
};

unique_ptr<A, Deleter> passthrough(unique_ptr<A, Deleter> a) {
    a->a = 42;
    cout << "i passed through\n";
    return a;
}

auto naked = new A{10};
auto a = std::unique_ptr<A, Deleter>{naked, Deleter{}};
int asdf() {
    a = passthrough(move(a));
    cout << a->a << '\n';
    auto b = std::unique_ptr<A, Deleter>{naked, Deleter{}};
    cout << (b->a = 1123) << '\n';
    return 0;
}

int main() {
    asdf();
    cout << "ended\n";
    return 0;
}