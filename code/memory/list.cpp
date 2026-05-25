#include<bits/stdc++.h>
using namespace std;

namespace dietcoke {

template <typename T>
struct Node {
    T val;
    shared_ptr<Node<T>> next;
    weak_ptr<Node<T>> prev;

    Node() : val(), next(nullptr) {}
    // universal reference binds to EVERYTHING and deduces accordingly
    // ! for univ ref, this type must be indepdent
    template <typename U>
    Node(U&& v) : val(std::forward<U>(v)), next(nullptr) {}
};

// REMEMBER ORDER OF INIT:
// - base classes in order of INHERITANCE DECLARATION
// - members in order of DECLARATION
// * Destructors fire in reverse order!

template <typename T>
class List
{
private:
    shared_ptr<Node<T>> _head; // head->next = first element, head->prev = last element, both point to head when empty
    size_t _size;

public:
    List() : _head(make_shared<Node<T>>()), _size(0) {
        cout << "default ctor\n";
        _head->next = _head;
        _head->prev = _head;
    }

    // move ctor
    List(List&& other) noexcept : _head(std::move(other._head)), _size(other._size) { cout << "move ctor\n"; other._size=0;  }

    // move assignment
    List& operator=(List&& other) noexcept {
        if (this == &other) return *this;
        cout << "move assign\n";
        _head = std::move(other._head);
        _size = other._size;

        other._size = 0;
        return *this;
    }

    // no copy assignment
    List& operator=(const List&) = delete;

    // copy ctor
    List(const List& other) {
        cout << "copy ctor\n";
        _head = make_shared<Node<T>>();
        _head->next = _head;
        _head->prev = _head;
        _size = 0;
        for (auto node = other._head->next; node != other._head; ) {
            push_back(node->val);
            node = node->next;
        }
    }

    ~List() {
        cout << "dtor\n";
        if (_head) _head->next = nullptr;  // ! there is still a shared_ptr cycle that needs to be broken
        // nothing to do
    }

    bool empty() const noexcept { return (_size==0); }
    size_t size() const noexcept { return _size; }

    shared_ptr<Node<T>> push_front(T val) {
        // construct
        auto node = make_shared<Node<T>>(std::move(val)); // regardless of nature of val MOVE IT
        node->next = _head->next;
        node->prev = _head;
        _head->next->prev = node;
        _head->next = node;

        _size++;
        return node;
    }

    shared_ptr<Node<T>> push_back(T val) {
        auto node = make_shared<Node<T>>(std::move(val));
        auto last = _head->prev.lock();  // make shared

        _head->prev = node;
        last->next = node;
        node->next = _head;
        node->prev = last;

        _size++;
        return node;
    }

    // ! may be dangling
    optional<T> front() const { return (empty() ? optional<T>(nullopt) : optional<T>(_head->next->val)) ; }
    optional<T> back() const { return (empty() ? optional<T>(nullopt) : optional<T>(_head->prev.lock()->val)) ; }

    bool pop_front() {
        if (empty())
            return false;

        auto node = _head->next;  // refc++
        _head->next = node->next;
        node->next->prev = _head;
        _size--;
        return true; // refc=0 now its gone
    }

    bool pop_back() {
        if (empty()) return false;

        auto node = _head->prev.lock();  // refc++
        _head->prev = node->prev;
        node->prev.lock()->next = _head;
        _size--;
        return true;
    }

    friend std::ostream& operator<<(std::ostream& os, const List<T>& lst) {
        auto node = lst._head->next;
        while (node != lst._head) {
            os << node->val << (node->next == lst._head ? "" : " ");
            node = node->next;
        }
        return os;
    }
};

}

int main() {
    using namespace dietcoke;

    cout << "==== Test 1: Empty list ====\n";
    {
        List<int> l;
        cout << "empty: " << l.empty() << ", size: " << l.size() << "\n";
        cout << "front exists? " << l.front().has_value() << "\n";
        cout << "back exists? " << l.back().has_value() << "\n";
    }

    cout << "\n==== Test 2: Single element ====\n";
    {
        List<int> l;
        l.push_back(42);
        cout << l << "\n";
        cout << "front: " << l.front().value() << ", back: " << l.back().value() << "\n";

        l.pop_front();
        cout << "after pop_front -> empty: " << l.empty() << "\n";
    }

    cout << "\n==== Test 3: Multiple push_back ====\n";
    {
        List<int> l;
        for (int i = 1; i <= 5; i++) l.push_back(i);
        cout << l << "\n";  // expect 1 2 3 4 5
    }

    cout << "\n==== Test 4: push_front ====\n";
    {
        List<int> l;
        for (int i = 1; i <= 5; i++) l.push_front(i);
        cout << l << "\n";  // expect 5 4 3 2 1
    }

    cout << "\n==== Test 5: Mixed ops ====\n";
    {
        List<int> l;
        l.push_back(1);
        l.push_back(2);
        l.push_back(3);
        l.push_back(4);
        l.push_back(5);
        cout << "initial: " << l << "\n";

        l.pop_front();  // remove 1
        l.pop_back();   // remove 5
        l.push_back(10);

        cout << "after ops: " << l << "\n";  // expect 2 3 4 10
    }

    cout << "\n==== Test 6: Pop until empty ====\n";
    {
        List<int> l;
        for (int i = 0; i < 5; i++) l.push_back(i);

        while (!l.empty()) {
            cout << "popping front: " << l.front().value() << "\n";
            l.pop_front();
        }

        cout << "final empty: " << l.empty() << "\n";
    }

    cout << "\n==== Test 7: Alternating push/pop stress ====\n";
    {
        List<int> l;
        for (int i = 0; i < 20; i++) {
            if (i % 2) l.push_front(i);
            else l.push_back(i);
        }
        cout << "after pushes: " << l << "\n";

        for (int i = 0; i < 10; i++) {
            if (i % 2) l.pop_front();
            else l.pop_back();
        }
        cout << "after pops: " << l << "\n";
    }

    cout << "\n==== Test 8: Copy constructor ====\n";
    {
        List<int> l;
        for (int i = 1; i <= 5; i++) l.push_back(i);

        List<int> l2(l);

        cout << "original: " << l << "\n";
        cout << "copy:     " << l2 << "\n";

        l.pop_front();
        l2.push_back(100);

        cout << "after modifying both:\n";
        cout << "original: " << l << "\n";
        cout << "copy:     " << l2 << "\n";
    }

    cout << "\n==== Test 9: Move constructor ====\n";
    {
        List<int> l;
        for (int i = 1; i <= 5; i++) l.push_back(i);

        List<int> l2(std::move(l));

        cout << "moved-to: " << l2 << "\n";
        cout << "moved-from empty? " << l.empty() << "\n";
    }

    cout << "\n==== Test 10: Move assignment ====\n";
    {
        List<int> l1;
        for (int i = 1; i <= 3; i++) l1.push_back(i);

        List<int> l2;
        for (int i = 10; i <= 12; i++) l2.push_back(i);

        l2 = std::move(l1);

        cout << "l2 after move: " << l2 << "\n";
        cout << "l1 empty? " << l1.empty() << "\n";
    }

    cout << "\n==== Test 11: Large stress ====\n";
    {
        List<int> l;
        for (int i = 0; i < 10000; i++) l.push_back(i);

        for (int i = 0; i < 5000; i++) l.pop_front();
        for (int i = 0; i < 5000; i++) l.pop_back();

        cout << "final size (expect 0): " << l.size() << "\n";
    }

    cout << "\n==== All tests done ====\n";
    return 0;
}