# Smart Ptrs
- always call `make_unique` / `make_shared` to construct (to copy a shared_ptr just copy the shared_ptr)
- never create two owners from one raw pointer (eg `shared_ptr<T> b(a.get())`) - each gets its own control block and both delete it -> double delete, UB!
- `weak_ptr` does not guarantee the value exists (it may be dead)
    - use `.lock()` before derefering etc.
