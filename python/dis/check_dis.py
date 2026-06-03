import dis
import inspect
from functional import generate_orders, process_orders

def inspect_fn(fn, show_info: bool = True, show_source: bool = True, show_dis: bool = False):
    co = fn.__code__
    if show_info:
        print(f"=== {fn.__qualname__} ===")
        print(f"  file       : {co.co_filename}:{co.co_firstlineno}")
        print(f"  args       : {co.co_varnames[:co.co_argcount]}")
        print(f"  locals     : {co.co_varnames}")
        print(f"  freevars   : {co.co_freevars}")
        print(f"  cellvars   : {co.co_cellvars}")
        print(f"  consts     : {co.co_consts}")
        print(f"  stack depth: {co.co_stacksize}")
        print(f"  flags      : {co.co_flags:#010x}")
        print()
    if show_source:
        print("--- source ---")
        print(inspect.getsource(fn))
        print()
    if show_dis:
        print("--- dis ---")
        dis.dis(fn)

def main():
    inspect_fn(process_orders, 0, 0, 1)


if __name__ == "__main__":
    main()