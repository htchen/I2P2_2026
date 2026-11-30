// Week 13 complete example. The numbered sections assemble every lecture
// fragment (and the exercise's Function hierarchy) into one C++17 program:
//   1. Function hierarchy   exercise path: leaves, composite, ownership
//   2. Shape hierarchy      Hour 1: substitution, override, contract check
//   3. Non-virtual interface Hour 1: GameObject::Update
//   4. Dispatch and slicing Hour 2: references versus by-value copies
//   5. Destruction trace    Hour 2: virtual destructor order
//   6. Rule composite       Hour 2: recursive Composite with unique_ptr
//   7. Strategy             Hour 3: composition instead of subclasses
//   8. Optional comparison  dynamic_cast and std::variant
#include <cmath>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <utility>
#include <variant>
#include <vector>

// ---------------------------------------------------------------- 1. Function

class Function {
 public:
  virtual ~Function() = default;
  virtual double Eval(double x) const = 0;
};

class Constant final : public Function {
 public:
  explicit Constant(double value) : value_{value} {
  }
  double Eval(double) const override {
    return value_;
  }

 private:
  double value_;
};

class Variable final : public Function {
 public:
  double Eval(double x) const override {
    return x;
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
    return left_->Eval(x) + right_->Eval(x);
  }

 private:
  std::unique_ptr<Function> left_;
  std::unique_ptr<Function> right_;
};

class Product final : public Function {
 public:
  Product(std::unique_ptr<Function> left, std::unique_ptr<Function> right)
      : left_{std::move(left)}, right_{std::move(right)} {
    if (left_ == nullptr || right_ == nullptr) {
      throw std::invalid_argument{"a Product requires two operands"};
    }
  }

  double Eval(double x) const override {
    return left_->Eval(x) * right_->Eval(x);
  }

 private:
  std::unique_ptr<Function> left_;
  std::unique_ptr<Function> right_;
};

class Negate final : public Function {
 public:
  explicit Negate(std::unique_ptr<Function> operand)
      : operand_{std::move(operand)} {
    if (operand_ == nullptr) {
      throw std::invalid_argument{"a Negate requires an operand"};
    }
  }

  double Eval(double x) const override {
    return -operand_->Eval(x);
  }

 private:
  std::unique_ptr<Function> operand_;
};

using FunctionList = std::vector<std::unique_ptr<Function>>;

FunctionList MakeSampleFunctions() {
  FunctionList functions;
  functions.push_back(std::make_unique<Constant>(0.5));
  functions.push_back(std::make_unique<Variable>());
  return functions;
}

// The contract every Function must keep: evaluation is repeatable.
bool CheckFunction(const Function& function, double x) {
  return function.Eval(x) == function.Eval(x);
}

void RunFunctionExamples() {
  std::cout << "== 1. Function hierarchy\n";
  const FunctionList functions = MakeSampleFunctions();
  for (const auto& function : functions) {
    std::cout << function->Eval(2.0) << '\n';
  }

  // (x + 4) * -x, built from owned children.
  const Product expression{
      std::make_unique<Sum>(std::make_unique<Variable>(),
                            std::make_unique<Constant>(4.0)),
      std::make_unique<Negate>(std::make_unique<Variable>())};
  std::cout << expression.Eval(3.0) << ' '
            << CheckFunction(expression, 3.0) << '\n';

  try {
    const Sum invalid{nullptr, std::make_unique<Variable>()};
  } catch (const std::invalid_argument& error) {
    std::cout << error.what() << '\n';
  }
}

// ------------------------------------------------------------------ 2. Shape

struct Point {
  double x;
  double y;
};

class Shape {
 public:
  virtual Point center() const = 0;
  virtual void Translate(Point offset) = 0;
  virtual double area() const = 0;
  virtual ~Shape() = default;
};

class Circle final : public Shape {
 public:
  Circle(Point center, double radius) : center_{center}, radius_{radius} {
    if (!std::isfinite(radius) || radius < 0.0) {
      throw std::invalid_argument{"radius must be finite and nonnegative"};
    }
  }

  Point center() const override {
    return center_;
  }

  void Translate(Point offset) override {
    center_.x += offset.x;
    center_.y += offset.y;
  }

  double area() const override {
    constexpr double kPi = 3.141592653589793;
    return kPi * radius_ * radius_;
  }

 private:
  Point center_;
  double radius_;
};

class Rectangle final : public Shape {
 public:
  Rectangle(Point corner, double width, double height)
      : corner_{corner}, width_{width}, height_{height} {
    if (!std::isfinite(width) || !std::isfinite(height) || width < 0.0 ||
        height < 0.0) {
      throw std::invalid_argument{
          "rectangle dimensions must be finite and nonnegative"};
    }
  }

  Point center() const override {
    return {corner_.x + width_ / 2.0, corner_.y + height_ / 2.0};
  }

  void Translate(Point offset) override {
    corner_.x += offset.x;
    corner_.y += offset.y;
  }

  double area() const override {
    return width_ * height_;
  }

 private:
  Point corner_;
  double width_;
  double height_;
};

void PrintArea(const Shape& shape) {
  std::cout << shape.area() << '\n';
}

// A reusable contract check: it knows only the Shape interface.
bool CheckShape(Shape& shape) {
  const Point before = shape.center();
  const double area = shape.area();
  shape.Translate({3.0, -1.0});
  shape.Translate({1.0, 1.0});
  const Point after = shape.center();
  return after.x == before.x + 4.0 && after.y == before.y &&
         shape.area() == area;
}

void PrintExampleAreas() {
  std::vector<std::unique_ptr<Shape>> shapes;
  shapes.push_back(std::make_unique<Circle>(Point{0, 0}, 2.0));
  shapes.push_back(std::make_unique<Rectangle>(Point{1, 1}, 3.0, 4.0));

  for (const auto& shape : shapes) {
    std::cout << shape->area() << '\n';
  }
}

void RunShapeExamples() {
  std::cout << "== 2. Shape hierarchy\n";
  Circle circle{{0.0, 0.0}, 2.0};
  Rectangle rectangle{{1.0, 1.0}, 3.0, 4.0};
  PrintArea(circle);
  PrintArea(rectangle);
  std::cout << CheckShape(circle) << CheckShape(rectangle) << '\n';

  Rectangle square{{0.0, 0.0}, 2.0, 2.0};
  Shape& shape = square;
  shape.Translate({1.0, 1.0});
  std::cout << shape.center().x << ' ' << shape.center().y << '\n';

  PrintExampleAreas();
}

// ------------------------------------------------- 3. Non-virtual interface

class GameObject {
 public:
  void Update(double seconds) {
    if (seconds < 0.0) throw std::invalid_argument{"negative time"};
    BeforeUpdate();
    DoUpdate(seconds);
    AfterUpdate();
  }
  virtual ~GameObject() = default;

 private:
  virtual void DoUpdate(double seconds) = 0;
  void BeforeUpdate() {
    std::cout << "before ";
  }
  void AfterUpdate() {
    std::cout << "after\n";
  }
};

class Tower final : public GameObject {
 private:
  void DoUpdate(double seconds) override {
    std::cout << "tower " << seconds << ' ';
  }
};

void RunNviExample() {
  std::cout << "== 3. Non-virtual interface\n";
  Tower tower;
  tower.Update(0.5);
  try {
    tower.Update(-1.0);
  } catch (const std::invalid_argument& error) {
    std::cout << error.what() << '\n';
  }
}

// ------------------------------------------------ 4. Dispatch and slicing

struct Base {
  virtual const char* Name() const {
    return "Base";
  }
  virtual ~Base() = default;
};

struct Derived : Base {
  const char* Name() const override {
    return "Derived";
  }
};

void ByValue(Base base) {
  std::cout << base.Name() << ' ';
}

void ByReference(const Base& base) {
  std::cout << base.Name() << ' ';
}

void RunSlicingExample() {
  std::cout << "== 4. Dispatch and slicing\n";
  Derived derived;
  ByValue(derived);      // slices: only the Base subobject is copied
  ByReference(derived);  // dispatches on the dynamic type
  std::cout << '\n';
}

// ------------------------------------------------------ 5. Destruction trace

struct Resource {
  virtual ~Resource() {
    std::cout << "~Resource ";
  }
};

struct OwnedResource : Resource {
  ~OwnedResource() override {
    std::cout << "~OwnedResource ";
  }
};

void RunDestructionExample() {
  std::cout << "== 5. Destruction trace\n";
  {
    std::unique_ptr<Resource> owner = std::make_unique<OwnedResource>();
  }
  std::cout << '\n';
}

// ----------------------------------------------------------- 6. Rule composite

class Rule {
 public:
  virtual ~Rule() = default;
  virtual double Evaluate(double x) const = 0;
};

class LiteralRule final : public Rule {
 public:
  explicit LiteralRule(double value) : value_{value} {
  }
  double Evaluate(double) const override {
    std::cout << "lit " << value_ << ' ';
    return value_;
  }

 private:
  double value_;
};

class InputRule final : public Rule {
 public:
  double Evaluate(double x) const override {
    std::cout << "in ";
    return x;
  }
};

class AddRule final : public Rule {
 public:
  AddRule(std::unique_ptr<Rule> left, std::unique_ptr<Rule> right)
      : left_{std::move(left)}, right_{std::move(right)} {
  }
  double Evaluate(double x) const override {
    const double left = left_->Evaluate(x);
    const double right = right_->Evaluate(x);
    return left + right;
  }

 private:
  std::unique_ptr<Rule> left_;
  std::unique_ptr<Rule> right_;
};

class MultiplyRule final : public Rule {
 public:
  MultiplyRule(std::unique_ptr<Rule> left, std::unique_ptr<Rule> right)
      : left_{std::move(left)}, right_{std::move(right)} {
  }
  double Evaluate(double x) const override {
    const double left = left_->Evaluate(x);
    const double right = right_->Evaluate(x);
    return left * right;
  }

 private:
  std::unique_ptr<Rule> left_;
  std::unique_ptr<Rule> right_;
};

void RunCompositeExample() {
  std::cout << "== 6. Rule composite\n";
  const AddRule rule{std::make_unique<LiteralRule>(2.0),
                     std::make_unique<MultiplyRule>(
                         std::make_unique<InputRule>(),
                         std::make_unique<LiteralRule>(3.0))};
  std::cout << rule.Evaluate(4.0) << '\n';
}

// --------------------------------------------------------------- 7. Strategy

class Movement {
 public:
  virtual Point Next(Point current, double seconds) = 0;
  virtual ~Movement() = default;
};

class LinearMovement final : public Movement {
 public:
  Point Next(Point current, double seconds) override {
    return {current.x + 2.0 * seconds, current.y};
  }
};

class HoldMovement final : public Movement {
 public:
  Point Next(Point current, double) override {
    return current;
  }
};

class MovingMonster {
 public:
  explicit MovingMonster(std::unique_ptr<Movement> movement)
      : movement_{std::move(movement)} {
    if (movement_ == nullptr) {
      throw std::invalid_argument{"movement is required"};
    }
  }

  Point Step(Point current, double seconds) {
    return movement_->Next(current, seconds);
  }

 private:
  std::unique_ptr<Movement> movement_;
};

void RunStrategyExample() {
  std::cout << "== 7. Strategy\n";
  MovingMonster runner{std::make_unique<LinearMovement>()};
  MovingMonster statue{std::make_unique<HoldMovement>()};
  const Point moved = runner.Step({1.0, 1.0}, 0.5);
  const Point held = statue.Step({1.0, 1.0}, 0.5);
  std::cout << moved.x << ' ' << moved.y << ' ' << held.x << ' ' << held.y
            << '\n';
  try {
    MovingMonster invalid{nullptr};
  } catch (const std::invalid_argument& error) {
    std::cout << error.what() << '\n';
  }
}

// ----------------------------------------------- 8. Optional comparison

using ShapeValue = std::variant<Circle, Rectangle>;

double Area(const ShapeValue& shape) {
  return std::visit([](const auto& value) { return value.area(); }, shape);
}

void RunOptionalComparison() {
  std::cout << "== 8. Optional dynamic_cast and variant\n";
  Circle circle{{0.0, 0.0}, 2.0};
  Shape* shape = &circle;
  std::cout << (dynamic_cast<Circle*>(shape) != nullptr)
            << (dynamic_cast<Rectangle*>(shape) != nullptr) << '\n';
  std::cout << Area(ShapeValue{Rectangle{{0.0, 0.0}, 2.0, 3.0}}) << '\n';
}

int main() {
  RunFunctionExamples();
  RunShapeExamples();
  RunNviExample();
  RunSlicingExample();
  RunDestructionExample();
  RunCompositeExample();
  RunStrategyExample();
  RunOptionalComparison();
}
