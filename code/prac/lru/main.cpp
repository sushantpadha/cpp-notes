#include "lru.hpp"
#include <iostream>
#include <string>

using std::cout;

int main() {
    auto lru = lru_cache<int, int>(3);
    lru.put(1, 2);
    lru.put(2, 3);
    lru.put(3, 5);
    cout << lru.get(1) << '\n';
    cout << "should evict 2 now\n";
    lru.put(4, 7);
    cout << "size=" << lru.size() << ": " << lru.has(1) << lru.has(2) << lru.has(3) << lru.has(4) << '\n';
    return 0;
}