# Smart Ptrs
- always call `make_unique` / `make_shared` to construct OR copy
- reassigning from pointer or smart_ptr object risks UB and double deletion!
- `weak_ptr` does not guarantee the value exists (it may be dead)
    - use `.lock()` before derefering etc.