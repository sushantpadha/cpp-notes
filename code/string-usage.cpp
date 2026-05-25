#include <string>
#include <iostream>
using namespace std;

int main() {
    cout << sizeof(string) << '\n';  // 32!
    string s = "hello world";  // ctor: string(const char*) — heap alloc

    // ===== ACCESS — return refs, no alloc =====
    char& c = s[0];            // operator[] — ref into buffer, no alloc, no bounds check
    char& c2 = s.at(0);        // ref, throws out_of_range if OOB
    char& f = s.front();       // ref to s[0]
    char& b = s.back();        // ref to s[n-1]
    const char* p = s.c_str(); // ptr into internal buffer — DANGLES if s modified/reallocated
    const char* d = s.data();  // same as c_str() since C++11

    // caveat: these refs/ptrs dangle after ANY reallocation
    s.reserve(1000);           // c,c2,f,b,p,d all potentially dangling now
    s.push_back('!');          // if realloc happens — same
    s[0] = 'H';                // ok — modifies in place if no realloc

    // ===== SIZE =====
    size_t n = s.size();       // O(1), returns size_t (unsigned — careful with n-1 when n=0)
    size_t cap = s.capacity(); // allocated buffer size, >= size
    bool empty = s.empty();    // O(1), prefer over s.size() == 0

    // ===== SUBSTR — always allocates, returns prvalue =====
    string sub = s.substr(0, 5);
    // substr(pos, len) — prvalue returned
    // string sub: move ctor from prvalue (or RVO — no copy)
    // caveat: throws out_of_range if pos > size()
    // caveat: len past end is silently clamped — no throw

    string sub2 = s.substr(6);  // from pos to end — same rules

    // ===== FIND — returns size_t, no alloc =====
    size_t pos = s.find("world");      // size_t index or string::npos
    size_t pos2 = s.find('o');         // first 'o'
    size_t pos3 = s.rfind('o');        // last 'o'
    size_t pos4 = s.find("xyz");       // string::npos — NOT -1
    // caveat: npos is SIZE_MAX — comparing to int -1 works due to implicit conv
    //         but never do: if (pos == -1) — use if (pos == string::npos)

    size_t pos5 = s.find_first_of("aeiou");   // first char that IS in set
    size_t pos6 = s.find_first_not_of("aeiou"); // first char NOT in set
    size_t pos7 = s.find_last_of("aeiou");

    // ===== COMPARE =====
    bool eq = (s == "hello world");  // O(n) comparison
    int cmp = s.compare("hello");    // 0/neg/pos like strcmp
    // operator< etc all work — lexicographic

    // ===== MODIFY — may reallocate, invalidates all refs/iters/ptrs =====
    s += " foo";            // append — may realloc. operator+= takes const string& or const char*
    s.append(" bar");       // same as +=
    s.push_back('!');       // single char append — amortized O(1), may realloc
    s.pop_back();           // removes last char — no realloc, O(1)
    s.insert(5, " there"); // insert at pos — O(n) shift, may realloc
    s.erase(5, 6);         // erase 6 chars at pos 5 — O(n) shift
    s.replace(0, 5, "bye"); // replace [pos, pos+len) with new string

    // ===== CONCATENATION — prvalues, watch for copies =====
    string a = "foo", bb = "bar";
    string cc = a + bb;
    // a+b: operator+ takes (const string&, const string&)
    // returns prvalue (new string) — move ctor into c (or RVO)
    // one alloc for result, no copy into c

    string d2 = a + b + "baz";
    // (a+b) → prvalue t1
    // t1 + "baz" → can move t1 (it's rvalue) into new string → prvalue t2
    // move ctor into d2
    // BUT: chained + still O(n) total chars — not O(n²) because of move

    // caveat: building string in loop with + IS O(n²)
    string result;
    for (int i = 0; i < 1000; i++)
        result += "x";   // OK — += amortized O(1) per char
    // result = result + "x" in loop — BAD, new alloc each iteration

    // ===== ASSIGN — copy vs move =====
    string x = "hi";
    string y = "there";

    y = x;             // copy assignment — deep copy, y gets own buffer
    y = std::move(x);  // move assignment — steals x's buffer, x = ""
    y = "literal";     // assign from const char* — may realloc or reuse buffer
    y.assign(5, 'a');  // "aaaaa" — reuses buffer if capacity sufficient

    // ===== CLEAR / RESIZE =====
    s.clear();         // size = 0, capacity unchanged, no dealloc
    s.resize(10);      // if grow: pads with '\0'. if shrink: truncates. may realloc
    s.resize(20, 'x'); // pad with 'x'
    s.shrink_to_fit(); // hint to release excess capacity — may or may not dealloc

    // ===== DTOR =====
    // string dtor fires when:
    // 1. local string goes out of scope
    // 2. delete on heap-allocated string
    // 3. containing object destructs (member string)
    // dtor: frees heap buffer if size > SSO threshold (~15 chars)
    //       for SSO strings: no heap to free, just trivial cleanup
    {
        string temp = "short";  // SSO — no heap alloc at all
    }   // dtor: nothing to free

    {
        string temp = "this is longer than fifteen characters";  // heap alloc
    }   // dtor: frees buffer

    // ===== STRING_VIEW — no alloc, no ownership =====
    string_view sv = s;         // points into s's buffer — zero copy
    string_view sv2 = s.substr(0, 5);  // WRONG: substr returns prvalue string
                                        // sv2 dangles immediately
    // correct:
    string_view sv3 = string_view(s).substr(0, 5);  // string_view::substr
                                                      // returns string_view — no alloc

    // sv dangles if s is modified (realloc) or destroyed
    s += "xxxxxxxxxxxxxxxxxxxxxx";  // potential realloc — sv now dangles
}