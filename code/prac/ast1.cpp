#include <iostream>
#include <memory>
#include <string>

// 1. The Base Node
struct ExprNode
{
    virtual ~ExprNode() = default;

    // Creates a deep copy of this node and its children
    virtual std::unique_ptr<ExprNode> clone() const = 0;

    // Returns a NEW AST representing the derivative with respect to 'var'
    virtual std::unique_ptr<ExprNode> derive(char var) const = 0;

    // Returns the mathematical string representation
    virtual std::string print() const = 0;
};

// 2. Number Node
struct NumberNode : public ExprNode
{
    int value;
    NumberNode(int val) : value(val)
    {
    }

    std::unique_ptr<ExprNode> clone() const override
    {
        return std::make_unique<NumberNode>(value);
    }

    std::unique_ptr<ExprNode> derive(char var) const override
    {
        // Derivative of a constant is 0
        return std::make_unique<NumberNode>(0);
    }

    std::string print() const override
    {
        return std::to_string(value);
    }
};

// 3. Variable Node
struct VarNode : public ExprNode
{
    char name;
    VarNode(char n) : name(n)
    {
    }

    std::unique_ptr<ExprNode> clone() const override
    {
        return std::make_unique<VarNode>(name);
    }

    std::unique_ptr<ExprNode> derive(char var) const override
    {
        // Derivative of x w.r.t x is 1. Otherwise, 0.
        return std::make_unique<NumberNode>(name == var ? 1 : 0);
    }

    std::string print() const override
    {
        return std::string(1, name);
    }
};

// --- YOUR TURN ---

// TASK 1: Implement AddNode
struct AddNode : public ExprNode {
    std::unique_ptr<ExprNode> left, right;

    AddNode(std::unique_ptr<ExprNode> l, std::unique_ptr<ExprNode> r) : left(std::move(l)), right(std::move(r)) {}

    std::unique_ptr<ExprNode> clone() const {
        return std::make_unique<AddNode>(left->clone(), right->clone());
    }

    std::unique_ptr<ExprNode> derive(char var) const {
        return std::make_unique<AddNode>(left->derive(var), right->derive(var));
    }

    std::string print() const {
        return "(" + left->print() + " + " + right->print() + ")";
    }
};

// TASK 2: Implement MulNode (You will need to use clone() here for the Product Rule!)
struct MulNode : public ExprNode {
    std::unique_ptr<ExprNode> left, right;

    MulNode(std::unique_ptr<ExprNode> l, std::unique_ptr<ExprNode> r) : left(std::move(l)), right(std::move(r))
    {
    }

    std::unique_ptr<ExprNode> clone() const
    {
        return std::make_unique<MulNode>(left->clone(), right->clone());
    }

    std::unique_ptr<ExprNode> derive(char var) const {
        return std::make_unique<AddNode>(std::make_unique<MulNode>(left->clone(), right->derive(var)), std::make_unique<MulNode>(left->derive(var), right->clone()));
    }

    std::string print() const {
        return "(" + left->print() + " * " + right->print() + ")";
    }
};

int main()
{
    // Let's build the AST for: f(x) = x * (2x + 3)
    auto x1 = std::make_unique<VarNode>('x');
    auto x2 = std::make_unique<VarNode>('x');
    auto two = std::make_unique<NumberNode>(2);
    auto three = std::make_unique<NumberNode>(3);

    auto y1 = std::make_unique<MulNode>(std::move(two), std::move(x2));
    auto y2 = std::make_unique<AddNode>(std::move(y1), std::move(three));

    // UNCOMMENT ONCE MULNODE IS BUILT:
    auto fx = std::make_unique<MulNode>(std::move(x1), std::move(y2));

    std::cout << "f(x) = " << fx->print() << "\n";

    auto dfx = fx->derive('x');
    std::cout << "f'(x) = " << dfx->print() << "\n";

    return 0;
}