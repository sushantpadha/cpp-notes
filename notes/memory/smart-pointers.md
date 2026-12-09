# Smart pointers

- Create with `std::make_unique` / `std::make_shared`, not `new`. One allocation for `make_shared` (object + control block), and no leak if another argument's constructor throws.
- Copy a `shared_ptr` by copying the `shared_ptr`, never by wrapping its `.get()` again.
- Never build two owning smart pointers from the same raw pointer: each gets its own control block and both `delete` it (double delete, UB). For `this`, inherit `std::enable_shared_from_this` and call `shared_from_this()`.
- `unique_ptr` is move-only; transfer with `std::move`.
- `weak_ptr` does not keep the object alive. Call `.lock()` to get a `shared_ptr` (empty if the object is gone) before using it.

Code: [`code/prac/uniq_ptr_full.cpp`](../../code/prac/uniq_ptr_full.cpp).
