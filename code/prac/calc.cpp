/*

E = N | (E) | E+E | E-E | E*E | E/E

[0+]2+3-51*4/2+3/2

dont need tree for this. total and last term.

*/

#include<string>
#include<string_view>
#include<iostream>
#include<vector>

using std::string, std::cout, std::cerr, std::vector, std::string_view;

enum class Operator {
    None,
    Plus,
    Minus,
    Times,
    Divide
};

std::ostream& operator<<(std::ostream& os, Operator op) {
    switch (op) {
        case Operator::None: return os << "None";
        case Operator::Plus: return os << "+";
        case Operator::Minus: return os << "-";
        case Operator::Times: return os << "*";
        case Operator::Divide: return os << "/";
    }
    return os;
}

inline bool is_digit(char c) { return c >= '0' && c <= '9'; }
inline Operator get_op(char c) {
    switch (c) {
        case '+': return Operator::Plus;
        case '-': return Operator::Minus;
        case '*': return Operator::Times;
        case '/': return Operator::Divide;
    }
    return Operator::Plus;
}
inline int get_value(char c) { return c - '0'; }

//----------------------------------------
struct Parser {
    int pos = 0;
    int len = 0;

    int parse(string_view s) {
        pos = 0;
        len = s.size();
        return _parse(s);
    }

    int _parse(string_view s) {
        int total = 0;
        int term = 0;
        Operator lastop = Operator::Plus;
        int n = 0;

        // ! encode leading +/- in `term`

        for (; pos < len; pos++)
        {
            const char c = s[pos];
            
            // recurse
            if (c=='(') {
                pos++;
                n = _parse(s);
                continue;
            }
            
            // base case
            if (c==' ') continue;
            if (c == ')') break;
            if (is_digit(c)) {
                n = n * 10 + get_value(c);
                // cerr << "n = " << n << "\n";
                continue;
            }
            auto op = get_op(c);
            
            if (lastop == Operator::Times) {
                term *= n;
            } else if (lastop == Operator::Divide) {
                if (n == 0) {
                    cerr << "Divide by zero\n";
                    return 0;
                }
                term /= n;
            } else {
                total += term;
                term = ((lastop == Operator::Plus) ? n : -n);
            }

            lastop = op;
            n = 0;
            // cerr << "lastop = " << lastop << "\n";
        }
        // handle trailing
        if (lastop == Operator::Times) {
            term *= n;
        }
        else if (lastop == Operator::Divide) {
            term /= n;
        }
        else {
            total += term;
            term = ((lastop == Operator::Plus) ? n : -n);
        }
        total += term;

        return total;
    }
};

int main() {
    string s;
    cout << "Calculator (doesn't support unary or implicit multiply)\nGrammar is E+E, E-E, E*E, E/E, (E), N\n";
    while(true) {
        cout << "> ";
        std::getline(std::cin, s);
        if (s.empty()) break;
        auto p = Parser();
        auto value = p.parse(s);
        cout << value << "\n";
    }
    return 0;
}