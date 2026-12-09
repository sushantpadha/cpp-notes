# [summ] move semantics

See the cppref articles for more info.

- Move semantics were formally introduced in C++11
- `a = std::move(b)` will bind first to `T&& other` else to `const T&` or `T` overloads, but never to `T&` overload
- **value semantics propagate upwards**
    - eg : `class Self { unique_ptr<T> ptr; }`
    - compiler will try to generate automatic copy ctor and copy assign but FAIL since unique_ptr has those deleted
    - so copy ctor and assign will be implicitly deleted for `Self`
- remember the rules
    - rule of 0: do not implement no copy move delete anything, let RAII handle it all
    - rule of 3: implement {copy ctor, copy assign, destruct} if you’re defining any subset of them
    - rule of 5: … with move ctor and assign

> 1. Guard with `this != &other`
> 2. Try to use copy[move]-and-swap : `friend void swap(...) noexcept`
> 3. Rule of 0 when optimizing! Trivially copyable wins!!!
> 4. `noexcept` WHEREVER possible

- *rule of 4: its easy to enforce correctness under exceptions by implement **SWAP** first*
- always implement as `friend void swap(T& a, T& b) noexcept { using std::swap; swap(...); ... }`
- **copy-and-swap is BAD when:**
    - you need allocator aware copy (for example u can copy/move data into existing allocation)
    - members involves complex initialization and state for eg sockets
    - too simple of a class that can be made trivially copyable
