# C++-references
C++ [C-pointers](../c/pointers.md) memory programming RAII

```cpp
int x;
int& r = x;  // defines r as lvalue reference to x
int&& rr = std::move(x);  // rvalue reference; `int&& rr = x` does NOT compile (x is lvalue)
```

Source: [en.cppreference.com | reference](https://en.cppreference.com/w/cpp/language/reference)
Extra: [SO: diff bw pointer var and reference var](https://stackoverflow.com/questions/57483/what-are-the-differences-between-a-pointer-variable-and-a-reference-variable) [GFG](https://www.geeksforgeeks.org/references-in-cpp/)

1. Acts as a reference to a variable
2. Must be initialized with declaration
   `int& a = x, b = y`  (`b` has type `int`)
   `int & a = x, & b = y` ✅
   `int x=10, & a = x` ✅
   > `&` is assoc with the identifier not the type
3. Cannot be rebound
4. Ptr has its own memory, `sizeof` and can be further used to create double, triple pointers
   These operations on a reference return the value being referenced itself
   > The reference is not an object hence has no memory (except in some rare cases)
5. Can't make arrays of refs or ptrs to refs
6. References to references [collapse](https://en.cppreference.com/w/cpp/language/reference#Reference_collapsing)
7. References cannot be set to `nullptr` and `void& ref` cannot be done

## Value Categories
[en.cppreference.com | value_category](https://en.cppreference.com/w/cpp/language/value_category)
### glvalue
- generalized lvalue
- an object in memory (*addressable*) can be lvalue or xvalue
### lvalue
- an [lvalue expression](https://en.cppreference.com/w/cpp/language/value_category#lvalue) is *addressable*
- can be used on both sides of an assignment operation
- only lvalue can be used to create modifiable lvalue references
- lvalue or rvalue can be used to create constant lvalue references
> ++a | --a | [compound] assignments
> function call/operator expr with return type lvalue ref
> any var, func, data member identifier? | indirection expression
> string literal

### xvalue
- expiring value
- its an object about to expire so its value can be safely moved via `std::move(x)` or `int&& b`
### rvalue
- an rvalue expression is *non-addressable*
- can be prvalue or xvalue
> a-- | a++ | arithmetic,logic,relational expressions
> address-of expression
> any non string literal
### prvalue
- a pure tmp value that is *non-addressable*
- eg: literals, tmp vals, 
## lvalue reference
1. binds to lvalue & allows modification
2. can act as alias to an object
3. can be used as ==return type. then function call becomes lvalue expression==
## const lvalue reference
1. binds to lvalues and rvalues & doesnt allow modification
2. const lvalue references can be used to ==extend lifetimes== (without modification)
## rvalue reference
1. binds to prvalues and xvalues & allows modification
2. ==allows pass-by-reference semantics==: *moving* values instead of *copying* increasing speed
3. can ==extend lifetimes of temporary objects and allow modification==
4. when a function has lvalue and rvalue ref overloads, rvalue ref overload binds to rvalues
### dangling references
accessing a rvalue or constant lvalue reference outside its scope (after destructor call) can be used in limited ways
> (btw: wrong-ish. lifetime extension only works when the temporary binds *directly* to a local ref. does NOT pass through fn calls: returning a ref to a local, or `const int& r = id(42);` where `id` returns its ref param = dangling = UB)

```cpp
void f(int& x)
void f(const int& x)
void f(int&& x)

int main() {
	int i = 1;
	const int ci = 2;
 
	f(i);  // calls f(int&)
	f(ci); // calls f(const int&)
	f(3);  // calls f(int&&)
		   // would call f(const int&) if f(int&&) overload wasn't provided
	f(std::move(i)); // calls f(int&&)
 
	// rvalue reference variables are lvalues when used in expressions
	int&& x = 1;
	f(x);            // calls f(int& x)
	f(std::move(x)); // calls f(int&& x)
}
```

### Usage
```cpp
void swap(int& x, int& y) {
	int tmp = x; x = y; y = tmp;
}

// can be replaced with [const] int y; FN CALL IS NOT AN ASSIGNABLE EXPR
int increment(int& x, const int& y) {
    x += y;
    return x;
}

// returning multiple values using reference
void sin_cos(double rad, double& sinx, double& cosx) {
    sinx = sin(rad); cosx = cos(rad);
}

// returns a reference; FN CALL IS AN ASSIGNABLE EXPR
int& maximum(int& x, int& y) {
	return ((x>y) ? x : y);
}

int main()
{
    int x = 2, y = 5;
    printf("x=%d, y=%d\n", x, y);
    swap(x, y);
    printf("x=%d, y=%d\n", x, y);
    printf("increment(x+y)=%d\n", increment(x,y));
    printf("x=%d, y=%d\n", x, y);

    printf("maximum(x,y)=%d\n", maximum(x,y));
    maximum(x,y) = 100;  // int& can be used as lvalue
    printf("maximum(x,y)=%d\n", maximum(x,y));
    printf("x=%d, y=%d\n", x, y);
	
	double t=3.14159/2, sint, cost;
	sin_cos(t, sint, cost);  // sets multiple variables
	printf("t=%f, sint=%f, cost=%f\n", t, sint, cost);
}
```
