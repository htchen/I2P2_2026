#include <iostream>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

class Function {
 public:
  virtual ~Function() = default;
  virtual double Eval(double x) const = 0;
};

class Constant final : public Function {
 public:
  explicit Constant(double value) : value_{value} {
  }
  double Eval(double x) const override {
    // TODO: a constant ignores x and returns value_.
    (void)x;
    (void)value_;
    return 0.0;
  }

 private:
  double value_;
};

class Variable final : public Function {
 public:
  double Eval(double x) const override {
    // TODO: the variable evaluates to the supplied x.
    (void)x;
    return 0.0;
  }
};

class Sum final : public Function {
 public:
  Sum(std::unique_ptr<Function> left, std::unique_ptr<Function> right)
      : left_{std::move(left)}, right_{std::move(right)} {
    if (left_ == nullptr || right_ == nullptr) {
      throw std::invalid_argument{"a Sum requires two operands"};
    }
  }

  double Eval(double x) const override {
    // TODO: evaluate both owned children and add their results.
    (void)x;
    return 0.0;
  }

 private:
  std::unique_ptr<Function> left_;
  std::unique_ptr<Function> right_;
};

// Hour 3 extension. Product owns two children, like Sum.
class Product final : public Function {
 public:
  Product(std::unique_ptr<Function> left, std::unique_ptr<Function> right)
      : left_{std::move(left)}, right_{std::move(right)} {
    if (left_ == nullptr || right_ == nullptr) {
      throw std::invalid_argument{"a Product requires two operands"};
    }
  }

  double Eval(double x) const override {
    // TODO: evaluate both owned children and multiply their results.
    (void)x;
    return 0.0;
  }

 private:
  std::unique_ptr<Function> left_;
  std::unique_ptr<Function> right_;
};

// Hour 3 extension. Negate is a unary branch that owns one child.
class Negate final : public Function {
 public:
  explicit Negate(std::unique_ptr<Function> operand)
      : operand_{std::move(operand)} {
    if (operand_ == nullptr) {
      throw std::invalid_argument{"a Negate requires an operand"};
    }
  }

  double Eval(double x) const override {
    // TODO: return the negated value of the owned operand.
    (void)x;
    return 0.0;
  }

 private:
  std::unique_ptr<Function> operand_;
};

// Hour 2 observation. Each destroyed Tracked adds one to the counter, so the
// test below can prove that deleting through Function* reaches this destructor.
class Tracked final : public Function {
 public:
  explicit Tracked(int* destroyed) : destroyed_{destroyed} {
  }
  ~Tracked() override {
    ++*destroyed_;
  }
  double Eval(double x) const override {
    return x;
  }

 private:
  int* destroyed_;
};

using FunctionList = std::vector<std::unique_ptr<Function>>;

FunctionList MakeSampleFunctions() {
  // TODO: add Constant{0.5}, then Variable, with std::make_unique.
  return {};
}

static bool Check(bool condition, const char* message) {
  if (!condition) {
    std::cerr << "check failed: " << message << '\n';
    return false;
  }
  return true;
}

int main() {
  const Constant constant{2.5};
  const Variable variable;
  if (!Check(constant.Eval(9.0) == 2.5, "Constant override") ||
      !Check(variable.Eval(9.0) == 9.0, "Variable override")) {
    return 1;
  }

  const FunctionList functions = MakeSampleFunctions();
  if (!Check(functions.size() == 2, "heterogeneous owning list") ||
      !Check(functions[0]->Eval(3.0) == 0.5,
             "dispatch through first base pointer") ||
      !Check(functions[1]->Eval(3.0) == 3.0,
             "dispatch through second base pointer")) {
    return 1;
  }

  const Sum expression{std::make_unique<Constant>(4.0),
                       std::make_unique<Variable>()};
  if (!Check(expression.Eval(3.0) == 7.0, "composite evaluation")) {
    return 1;
  }

  const Product product{
      std::make_unique<Sum>(std::make_unique<Variable>(),
                            std::make_unique<Constant>(4.0)),
      std::make_unique<Negate>(std::make_unique<Variable>())};
  if (!Check(product.Eval(3.0) == -21.0, "nested Product and Negate")) {
    return 1;
  }

  bool rejected = false;
  try {
    const Sum invalid{nullptr, std::make_unique<Variable>()};
  } catch (const std::invalid_argument&) {
    rejected = true;
  }
  if (!Check(rejected, "Sum rejects a missing operand")) {
    return 1;
  }

  int destroyed = 0;
  {
    FunctionList owned;
    owned.push_back(std::make_unique<Tracked>(&destroyed));
    owned.push_back(std::make_unique<Tracked>(&destroyed));
  }
  if (!Check(destroyed == 2,
             "base-pointer deletion runs derived destructors")) {
    return 1;
  }

  std::cout << "all Week 13 starter checks passed\n";
  return 0;
}
