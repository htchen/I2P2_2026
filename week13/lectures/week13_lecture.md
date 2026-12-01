# Week 13 Lecture Notes — Inheritance and Runtime Polymorphism

> December 1, 2026 · Source lineage: previous Classes III material and the
> class-hierarchy/variant sections of the 2025 Week 7 and Week 14 notebooks

> Python bridge: [Python Contrast Companion for Week 13](week13_python_companion.md)

---

## Student route

- **Core:** call an override through a base reference, preserve safe destruction
  through a virtual destructor, own heterogeneous objects with `unique_ptr`, and
  build a composite through the same interface.
- **Practice:** complete the [Week 13 exercise](lecture_exercises/week13_ex.md),
  which transfers the same design from shapes to numeric functions. Compare
  afterward with [the complete example](examples.cpp).
- **Optional:** `std::variant`, downcasting, and multiple-interface designs are
  alternatives or extensions; they are not required by the core exercise.
- **Python bridge:** use the companion to compare dynamic dispatch while keeping
  C++ ownership and destruction explicit.

---

## Learning objectives

By the end of this lecture, you should be able to:

1. Define an abstract interface with virtual functions.
2. Override behavior safely through references and pointers.
3. Explain why a polymorphic base needs a virtual destructor.
4. Avoid object slicing and preserve explicit polymorphic ownership.
5. Decide between inheritance and composition from the required substitution
   and variation.
6. Design a recursive polymorphic Composite with explicit construction,
   evaluation, transformation, and ownership contracts.

---

## Three-hour plan

| Hour | Main question | In-class production |
|------|---------------|---------------------|
| 1 | What contract makes derived objects genuinely substitutable? | Implement and test a Shape hierarchy |
| 2 | How do dispatch, destruction, and ownership interact? | Trace polymorphic calls and study one recursive Composite in depth |
| 3 | When should a design use inheritance or composition? | Compare alternatives and refactor one final-project hierarchy |

Each hour alternates explanation, dispatch and ownership traces, live coding,
and short practice. Exercises labelled **Core live** belong to the planned
classroom route. Exercises labelled **Extension** may move to the lab or
independent study when the class needs more time.

### Inline practice routine

For each **Try it now** activity:

1. predict the output, selected function, owner, or compiler decision before
   running code;
2. identify the base-class contract and the static and dynamic types involved;
3. compile valid examples with
   `c++ -std=c++17 -Wall -Wextra -Wpedantic`;
4. compare the observation with the hidden solution; and
5. explain which behavior is a general substitution or ownership principle and
   which part is specific C++ syntax.

Only the question is visible initially. Expand **Reveal solution** after making
an attempt. Every solution identifies whether its text is terminal output, a
compile-time diagnostic, a dispatch/ownership trace, or a design explanation
with no output.

- **Core live:** part of the planned in-class route.
- **Extension:** additional practice for the lab or later review.

Every C++ block in this note is a complete program with its own headers and
`main`, so you can copy any one into a file and compile it. The class
definitions are therefore repeated; read the repetition as the price of a block
you can run. Two blocks deliberately do not compile (the `override` near miss
and passing an abstract `Shape` by value), and their text quotes the
diagnostic. The same material, assembled once, is
[`examples.cpp`](examples.cpp) in eight sections that print the output the
solutions quote.

The core-live activities total about 19 minutes in Hour 1, 19 minutes in Hour
2, and 19 minutes in Hour 3. The remaining time is for explanation, live
coding, questions, transitions, and a short break.

---

## Hour 1 — Abstract interfaces and substitutable overrides

> **Hour 1 route:** [Why introduce an abstraction?](#1-why-introduce-an-abstraction)
> → [Public inheritance means “can be used as”](#2-public-inheritance-means-can-be-used-as)
> → [Override the contract](#3-override-the-contract)
> → [A derived class must keep the base promise](#a-derived-class-must-keep-the-base-promise)
> → [Non-virtual interface pattern](#non-virtual-interface-pattern)
> → [studio](#hour-1-studio)

Week 12 established that one object must own each resource and that a base
pointer deletes correctly only when destruction is deliberate. Week 13 adds a
second axis of variation: client code holds an owner or borrower of a *base*
type, while the actual object may be any derived type. The ownership rules from
Week 12 are therefore a prerequisite for every polymorphic container below.

### 1. Why introduce an abstraction?

Suppose a drawing program stores circles and rectangles separately. Every new
operation repeats the type decision:

```cpp
#include <iostream>

enum Kind { CircleKind, RectangleKind };

struct CircleData {
  double radius;
};

struct RectangleData {
  double width;
  double height;
};

void DrawCircle(const CircleData& circle) {
  std::cout << "circle " << circle.radius << '\n';
}

void DrawRectangle(const RectangleData& rectangle) {
  std::cout << "rectangle " << rectangle.width << 'x' << rectangle.height
            << '\n';
}

int main() {
  Kind kind = CircleKind;
  CircleData circle{2.0};
  RectangleData rectangle{3.0, 4.0};

  if (kind == CircleKind) {
    DrawCircle(circle);
  } else if (kind == RectangleKind) {
    DrawRectangle(rectangle);
  }
}
```

Terminal output:

```text
circle 2
```

The same branch appears again for `area`, `Translate`, and later for every new
shape. An **abstraction** gives client code one small promise—“this object can
report its center, move, and report its area”—without requiring the client to
know the concrete shape.

```mermaid
flowchart TD
    client["client code<br/>uses a Shape reference"] --> shape["Shape interface"]
    shape --> circle["Circle"]
    shape --> rectangle["Rectangle"]
```

The client depends on the stable interface. Each concrete type supplies its own
implementation. This is useful only when the common promise is genuine; an
interface created merely to avoid a few repeated lines can make a design harder
to understand.

#### Try it now [Core live] — add a type without editing the client (3 minutes)

Using the type-switch code above, list the places that change when a `Triangle`
is added. Then list the places that change if clients use `const Shape&` and
`Triangle` derives from `Shape`.

<details>
<summary>Reveal solution</summary>

With the type switch, every function that branches on `kind` (draw, area,
translate, and any later operation) needs a new case, and a forgotten case
silently misbehaves. With the interface, the new class implements the three
pure virtual functions and the compiler rejects it if one is missing; clients
that use `const Shape&` do not change at all. This is a change-impact
comparison; there is no terminal output.

</details>

---

### 2. Public inheritance means “can be used as”

Use public inheritance when every derived object can be used wherever the base
interface is expected without violating its contract. This property is called
**substitutability**: code written for `Shape&` must work correctly when the
actual object is a `Circle` or `Rectangle`.

```cpp
#include <iostream>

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

class UnitSquare final : public Shape {
 public:
  Point center() const override {
    return {0.5, 0.5};
  }
  void Translate(Point) override {
  }
  double area() const override {
    return 1.0;
  }
};

int main() {
  UnitSquare square;
  const Shape& shape = square; /* a concrete object through the interface */
  std::cout << shape.area() << '\n';
  /* Shape bare;  // error: Shape is abstract */
}
```

Terminal output:

```text
1
```

Removing the comment around `Shape bare;` makes the program fail to compile.

A pure virtual function (`= 0`) makes `Shape` abstract. It describes an
interface; `Shape shape;` is ill-formed because no complete base behavior exists.

#### Try it now [Core live] — substitute through a reference (4 minutes)

Given `Circle circle{{0.0, 0.0}, 2.0};` and `Rectangle rect{{1.0, 1.0}, 3.0, 4.0};`
and the function `void PrintArea(const Shape& shape)` from Hour 2, predict the
two printed lines. Which line of this fragment would not compile?

```cpp
#include <cmath>
#include <iostream>
#include <stdexcept>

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
    constexpr double pi = 3.141592653589793;
    return pi * radius_ * radius_;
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

int main() {
  Circle circle{{0.0, 0.0}, 2.0};
  Rectangle rect{{1.0, 1.0}, 3.0, 4.0};

  PrintArea(circle);
  PrintArea(rect);
  /* Shape bare;  // error: abstract class */
}
```

<details>
<summary>Reveal solution</summary>

Terminal output (after removing the last line, which cannot compile):

```text
12.5664
12
```

`pi * 2 * 2` is about `12.5664` with default stream precision; `3 * 4` is `12`.
`Shape bare;` is rejected because `Shape` has pure virtual functions and is
therefore an abstract class. Both objects are accepted by `PrintArea` because
each is-a `Shape` and keeps its contract.

</details>

---

### 3. Override the contract

```cpp
#include <cmath>
#include <iostream>
#include <stdexcept>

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
    constexpr double pi = 3.141592653589793;
    return pi * radius_ * radius_;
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

int main() {
  Circle circle{{0.0, 0.0}, 2.0};
  Rectangle rectangle{{1.0, 1.0}, 3.0, 4.0};
  std::cout << circle.area() << ' ' << rectangle.area() << '\n';
  try {
    Circle invalid{{0.0, 0.0}, -1.0};
  } catch (const std::invalid_argument& error) {
    std::cout << error.what() << '\n';
  }
}
```

Terminal output:

```text
12.5664 12
radius must be finite and nonnegative
```

`override` asks the compiler to verify that a base virtual function is actually
being overridden. It catches parameter, `const`, and spelling mismatches.
`final` prevents further derivation when the design intends a leaf class.

For example, this is probably a mistake:

```cpp
class Actor {
 public:
  virtual void Attack(int damage) = 0;
  virtual ~Actor() = default;
};

class Monster : public Actor {
 public:
  void Attack() {
  } /* a different overload; does not override Attack(int) */
};

int main() {
  Monster monster; /* error: Monster is still abstract */
}
```

This complete program does not compile, which is the point: `Monster` never
supplied `Attack(int)`, so it remains abstract and cannot be instantiated. A
typical diagnostic is `cannot declare variable 'monster' to be of abstract type
'Monster'`. Writing `void Attack() override` would move the error to the
definition and name the real mistake.

Writing `void Attack() override` makes the compiler reject the mismatch at the
definition. Without `override`, the error may be discovered much later when the
class remains abstract or a call through the base interface cannot reach the
intended function. Treat `override` as a compile-time safety check, not only as
documentation.

#### Try it now [Core live] — let the compiler find a near miss (4 minutes)

Write `void Attack() override {}` in `Monster`, derived from the `Actor` shown
above, and predict the diagnostic. Then name two other one-character mistakes
that `override` catches in `Circle`.

<details>
<summary>Reveal solution</summary>

This is a compile-time diagnostic, not terminal output:
`'void Monster::Attack()' marked 'override', but does not override`. The base
declares `Attack(int)`, so `Attack()` is a different overload. Two other
mistakes it catches are omitting the trailing `const` on `area() const` (a
different function signature), and changing a parameter type such as
`Translate(Point)` to `Translate(double)`. Without `override`, `Monster` would
remain abstract or the base call would reach the wrong function.

</details>

---

### A derived class must keep the base promise

If `Shape::translate` accepts every finite offset, `Circle::translate` cannot
silently reject negative offsets. A derived operation may guarantee more in its
result but must not demand more from callers using the base contract.

Create contract tests that run against a `Shape&` and reuse them for every
derived type. This catches behavioral incompatibility that `override` syntax
alone cannot detect.

#### Try it now [Core live] — write one reusable contract check (4 minutes)

For `Rectangle r{{0.0, 0.0}, 2.0, 2.0}` used through `Shape& shape = r;`, write
the assertions for “after `Translate({1, 1})` the center moves by `{1, 1}`” and
predict the center. Why would a `Circle::Translate` that throws for a negative
offset violate substitution?

<details>
<summary>Reveal solution</summary>

The center starts at `{1, 1}` and ends at `{2, 2}`. A complete check:

```cpp
#include <cmath>
#include <iostream>
#include <stdexcept>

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
    constexpr double pi = 3.141592653589793;
    return pi * radius_ * radius_;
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

int main() {
  Rectangle r{{0.0, 0.0}, 2.0, 2.0};
  Shape& shape = r;
  shape.Translate({1.0, 1.0});
  std::cout << shape.center().x << ' ' << shape.center().y << '\n';
}
```

Terminal output:

```text
2 2
```

A reusable check calls only `shape.center()` and `shape.Translate()`, so the
same function can be run on every derived type. The base contract accepts every
finite offset, so a `Circle` that rejects a negative offset demands more from
callers than the base does. Code written against `Shape&` could then fail for a
circle even though it was valid for a rectangle. This is a contract check; the
printed digits come from the check's own `cout` statement.

</details>

---

### Non-virtual interface pattern

> **Supporting design pattern:** first master an abstract interface, correct
> overrides, virtual destruction, and explicit ownership. This private-virtual
> customization pattern is an additional way for a base class to enforce a
> workflow.

```cpp
#include <iostream>
#include <stdexcept>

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

int main() {
  Tower tower;
  tower.Update(0.5);
}
```

Terminal output:

```text
before tower 0.5 after
```

The public nonvirtual function enforces common checks and sequencing; derived
classes customize only the intended step. A derived class may override a
`private virtual` function even though it cannot call that function directly.
Keeping `DoUpdate` private prevents callers and derived classes from bypassing
the public `Update` sequence:

```text
Update(seconds)
    -> validate seconds
    -> BeforeUpdate()
    -> DoUpdate(seconds)   // the derived behavior
    -> AfterUpdate()
```

This pattern separates two questions: the base class controls **when** the
steps run, while the derived class supplies **what** happens in the designated
step.

#### Try it now [Core live] — follow the fixed sequence (4 minutes)

For a `Tower` that overrides only `DoUpdate(double)` to print `tower <seconds>`,
and a base `Update` that prints `before ` and `after`, predict the output of
`Update(0.5)` and the result of `Update(-1)`. Why can no caller skip
`BeforeUpdate`?

<details>
<summary>Reveal solution</summary>

Terminal output of `Update(0.5)`:

```text
before tower 0.5 after
```

`Update(-1)` throws `std::invalid_argument` with `negative time` before any
step runs. Callers can reach only the public nonvirtual `Update`; `DoUpdate` is
private, so neither a client nor a derived class can invoke it directly and
bypass the sequence. The derived class still overrides the private function, so
dynamic dispatch selects `Tower::DoUpdate`.

</details>

---

### Hour 1 studio

Run the same center/translate/area contract tests against the supplied `Circle`
and `Rectangle` through `Shape&`. Then create a deliberately incorrect override
by omitting `const` or changing a parameter type, observe the compiler error, and
repair it. Do not add `CompositeShape` yet: Hour 2 introduces polymorphic
ownership before constructing a branch that owns child shapes.

#### Try it now [Extension] — write the reusable contract suite (8 minutes)

Write `void CheckShape(Shape& shape)` that verifies translation changes the
center by the offset, repeated translation composes, and `area()` is unchanged
by translation. Call it for `Circle` and `Rectangle`.

<details>
<summary>Reveal solution</summary>

```cpp
#include <cmath>
#include <iostream>
#include <stdexcept>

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
    constexpr double pi = 3.141592653589793;
    return pi * radius_ * radius_;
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
bool CheckShape(Shape& shape) {
  const Point before = shape.center();
  const double area = shape.area();
  shape.Translate({3.0, -1.0});
  shape.Translate({1.0, 1.0});
  const Point after = shape.center();
  return after.x == before.x + 4.0 && after.y == before.y &&
         shape.area() == area;
}

int main() {
  Circle circle{{0.0, 0.0}, 2.0};
  Rectangle rectangle{{1.0, 1.0}, 3.0, 4.0};
  std::cout << CheckShape(circle) << CheckShape(rectangle) << '\n';
}
```

The exact `==` on doubles is justified here only because these small integral
values are exactly representable; use a tolerance for general geometry. The
function knows only `Shape`, so a new derived class is tested without edits. It
returns `true` for both supplied shapes and `false` for a derived class that
changes its area when translated. This is a test design; the check itself
prints nothing.

</details>

---

## Hour 2 — Dynamic dispatch, ownership, and destruction

> **Hour 2 route:** [Dynamic dispatch requires indirection](#4-dynamic-dispatch-requires-indirection)
> → [Polymorphic ownership](#5-polymorphic-ownership)
> → [What virtual dispatch stores conceptually](#what-virtual-dispatch-stores-conceptually)
> → [Destruction trace](#destruction-trace)
> → [Access control](#6-access-control)
> → [Recursive Composite case study](#recursive-composite-case-study)

### 4. Dynamic dispatch requires indirection

```cpp
#include <cmath>
#include <iostream>
#include <stdexcept>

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
    constexpr double pi = 3.141592653589793;
    return pi * radius_ * radius_;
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

void DemonstrateDispatch() {
  Circle circle{{0.0, 0.0}, 2.0};
  PrintArea(circle); /* calls Circle::area */
}

int main() {
  DemonstrateDispatch();
}
```

Terminal output:

```text
12.5664
```

The function accepts a base reference, but the virtual call selects behavior
using the object's dynamic type at run time.

Passing by value would slice:

```cpp
class Shape {
 public:
  virtual double area() const = 0;
  virtual ~Shape() = default;
};

void Wrong(Shape) { /* error: abstract Shape cannot be a by-value parameter */
}

int main() {
}
```

This complete program does not compile: the compiler reports
`cannot declare parameter to be of abstract type 'Shape'` (the exact wording
varies by compiler).

For a nonabstract base, copying a derived value into a base object discards the
derived part. Polymorphic APIs use references or pointers.

#### Try it now [Core live] — see slicing (4 minutes)

For `struct Base { virtual const char* Name() const { return "Base"; } virtual ~Base() = default; };`
and `struct Derived : Base { const char* Name() const override { return "Derived"; } };`
predict the output:

```cpp
#include <iostream>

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

void ByValue(Base b) {
  std::cout << b.Name() << ' ';
}

void ByRef(const Base& b) {
  std::cout << b.Name() << ' ';
}

int main() {
  Derived d;
  ByValue(d);
  ByRef(d);
  std::cout << '\n';
}
```

<details>
<summary>Reveal solution</summary>

Terminal output:

```text
Base Derived 
```

`ByValue` copies only the `Base` subobject into a new `Base` object, so the
dynamic type is `Base` and the derived part is discarded. `ByRef` binds to the
original `Derived` object and dispatches to `Derived::Name`. Take a reference or
pointer whenever the dynamic type matters.

</details>

---

### 5. Polymorphic ownership

```cpp
#include <cmath>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>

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
    constexpr double pi = 3.141592653589793;
    return pi * radius_ * radius_;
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

void PrintExampleAreas() {
  std::vector<std::unique_ptr<Shape>> shapes;
  shapes.push_back(std::make_unique<Circle>(Point{0, 0}, 2.0));
  shapes.push_back(std::make_unique<Rectangle>(Point{1, 1}, 3.0, 4.0));

  for (const auto& shape : shapes) {
    std::cout << shape->area() << '\n';
  }
}

int main() {
  PrintExampleAreas();
}
```

`unique_ptr<Shape>` owns one dynamically allocated object whose concrete type
may vary. Destroying through the base pointer calls the correct derived
destructor only because `Shape::~Shape` is virtual.

#### Try it now [Core live] — own mixed shapes (4 minutes)

Predict the output of the loop in `PrintExampleAreas`. Who owns each shape,
what is `shape` inside the loop, and what happens to the objects when
`shapes` goes out of scope?

<details>
<summary>Reveal solution</summary>

Terminal output (one area per line):

```text
12.5664
12
```

The vector owns both objects through `unique_ptr<Shape>`. In the range loop,
`shape` is a `const unique_ptr<Shape>&`: it borrows the owner without copying it
(a copy would not compile), and `shape->area()` dispatches dynamically. At scope
exit the vector destroys each `unique_ptr`, which deletes through `Shape*` and
runs the derived destructor because the base destructor is virtual.

</details>

---

### What virtual dispatch stores conceptually

Typical implementations give a polymorphic object a hidden pointer to a table
of virtual functions. A call through `Shape&` uses that table to select the
derived override. The standard specifies behavior, not a particular table
layout; use this model for reasoning, not portable pointer arithmetic.

Virtual dispatch usually adds one indirection and may limit inlining. That cost
is often negligible next to game rendering or allocation, but measure when it
matters instead of eliminating abstraction speculatively.

#### Try it now [Extension] — explain a call without relying on layout (3 minutes)

State what must be true for `shape.area()` through a `const Shape&` to choose
`Circle::area`, and what you may not conclude about the hidden pointer.

<details>
<summary>Reveal solution</summary>

The object must be a `Circle` (or derived from it) and `area` must be virtual in
the base; the call is then resolved from the object's dynamic type at run time.
The usual table-and-hidden-pointer picture is a reasoning model. The standard
does not specify its layout, so no portable program may read, copy, or compute
with that pointer. This is a conceptual explanation with no output.

</details>

---

### Destruction trace

Create a derived class with an owned vector/resource and instrument base and
derived destructors. Destroy through `unique_ptr<Shape>` and confirm derived
cleanup precedes base cleanup. Discuss what a nonvirtual base destructor would
fail to do without executing that undefined behavior.

Rule: if a class has any virtual function and objects may be deleted through a
base pointer, give it a public virtual destructor (or deliberately prevent such
deletion with a protected nonvirtual destructor in advanced designs).

#### Try it now [Core live] — order the destructors (5 minutes)

For `struct B2 { virtual ~B2() { std::cout << "~B2 "; } };` and
`struct D2 : B2 { ~D2() override { std::cout << "~D2 "; } };`, predict the
output when `std::unique_ptr<B2> p = std::make_unique<D2>();` goes out of scope.
What would be wrong if `~B2` were not virtual?

<details>
<summary>Reveal solution</summary>

A complete program:

```cpp
#include <iostream>
#include <memory>

struct B2 {
  virtual ~B2() {
    std::cout << "~B2 ";
  }
};

struct D2 : B2 {
  ~D2() override {
    std::cout << "~D2 ";
  }
};

int main() {
  {
    std::unique_ptr<B2> p = std::make_unique<D2>();
  }
  std::cout << '\n';
}
```

Terminal output:

```text
~D2 ~B2 
```

The virtual call runs the most derived destructor first, then the base
destructor. If `~B2` were nonvirtual, `delete` through a `B2*` that points to a
`D2` would be undefined behavior: `D2`'s destructor might not run and its
resources could leak. Do not run that variant; the standard gives no output to
predict.

</details>

---

### 6. Access control

- `public`: accessible through the interface.
- `protected`: accessible in the class and derived classes.
- `private`: accessible only to the class and its friends.

Prefer private data even in base classes. Protected data couples every derived
class to the representation. A protected helper function can expose a narrower
extension point.

Public inheritance normally preserves the public interface. Private inheritance
is closer to an implementation technique; composition is usually clearer.

#### Try it now [Extension] — choose the access level (3 minutes)

A base class `Enemy` has `protected: int health_;`. Describe one way a derived
`Boss` can bypass an invariant, and propose a narrower design.

<details>
<summary>Reveal solution</summary>

A derived class can assign any value to `health_` (for example a negative
number), bypassing a check the base intended to enforce, and every derived class
now depends on the field. Keep `health_` private and offer a protected or public
operation such as `TakeDamage(int)` that clamps and maintains the invariant.
This is an interface design discussion; no output.

</details>

---

### Recursive Composite case study

Composite is the hour's one detailed polymorphic design. `std::variant` is
retained later as a comparison, not developed as a second full implementation.

Some domains contain leaf and branch objects that clients should treat through
one interface. Consider a scoring expression with this conceptual hierarchy:

```text
Rule (abstract)
├── literal value
├── input lookup
├── unary rule  ── owns one child Rule
└── binary rule ── owns left and right Rule objects plus an operation tag
```

This is the **Composite** pattern: a branch contains objects satisfying the same
interface as the branch itself. A read-only operation such as
`evaluate(context)` recursively dispatches through the children. Its interface
should be `const` because evaluation observes the model rather than changing its
structure.

The abstract base needs a virtual destructor and a precise domain/error
contract. Every concrete override must handle its valid state or report failure
consistently; falling out of a non-void override or silently accepting an unknown
operation is not a valid default. Store operation choices with `enum class`
rather than loosely interpreted characters when the set is closed.

#### Try it now [Core live] — trace a recursive evaluation (6 minutes)

With `Rule` having `virtual double Evaluate(double x) const = 0;`, build
`Add(Literal(2), Mul(Input(), Literal(3)))` and evaluate it with `x = 4`. Each
leaf prints its name when evaluated (`lit 2`, `in`, `lit 3`). Predict the
printed order and the result, and say which node owns which child.

<details>
<summary>Reveal solution</summary>

A complete program:

```cpp
#include <iostream>
#include <memory>
#include <utility>

class Rule {
 public:
  virtual double Evaluate(double x) const = 0;
  virtual ~Rule() = default;
};

class Literal final : public Rule {
 public:
  explicit Literal(double value) : value_{value} {
  }
  double Evaluate(double) const override {
    std::cout << "lit " << value_ << ' ';
    return value_;
  }

 private:
  double value_;
};

class Input final : public Rule {
 public:
  double Evaluate(double x) const override {
    std::cout << "in ";
    return x;
  }
};

class Add final : public Rule {
 public:
  Add(std::unique_ptr<Rule> left, std::unique_ptr<Rule> right)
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

class Mul final : public Rule {
 public:
  Mul(std::unique_ptr<Rule> left, std::unique_ptr<Rule> right)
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

int main() {
  const Add rule{std::make_unique<Literal>(2.0),
                 std::make_unique<Mul>(std::make_unique<Input>(),
                                       std::make_unique<Literal>(3.0))};
  std::cout << rule.Evaluate(4.0) << '\n';
}
```

Terminal output (evaluation is left child first):

```text
lit 2 in lit 3 14
```

The result is `2 + 4 * 3 = 14`. `Add` owns two children through
`unique_ptr<Rule>`: the literal and the `Mul`, which in turn owns `Input` and
`Literal(3)`. Evaluation only borrows the children, so it is `const`. Destroying
the root through its owner releases each node once, with a virtual destructor
in `Rule` making each deletion correct. The output shows the call order of
dynamic dispatch, not an optimized evaluation order.

</details>

---

## Hour 3 — Composition and existing-project architecture

> **Hour 3 route:** [Composition before inheritance](#7-composition-before-inheritance)
> → [Strategy through composition](#strategy-through-composition)
> → [Final-project reading strategy](#8-final-project-reading-strategy)
> → [architecture review](#hour-3-architecture-review)
> → [Final-project handoff — Design a thin vertical slice](#final-project-handoff--design-a-thin-vertical-slice)

### 7. Composition before inheritance

“A game entity has a position” suggests composition:

```cpp
#include <iostream>

struct Point {
  double x{0.0};
  double y{0.0};
};

struct Transform {
  Point position{0.0, 0.0};
};

struct Sprite {
  int asset_id{0};
};

class Entity {
 public:
  void Move(Point offset) {
    transform_.position.x += offset.x;
    transform_.position.y += offset.y;
  }
  Point position() const {
    return transform_.position;
  }
  int asset_id() const {
    return sprite_.asset_id;
  }

 private:
  Transform transform_;
  Sprite sprite_;
};

int main() {
  Entity entity;
  entity.Move({3.0, 4.0});
  std::cout << entity.position().x << ' ' << entity.position().y << ' '
            << entity.asset_id() << '\n';
}
```

Terminal output:

```text
3 4 0
```

“A tower is a kind of game object that satisfies the game-object interface” may
justify inheritance. Ask:

1. Does the derived type preserve every base precondition and postcondition?
2. Will clients benefit from treating different derived types uniformly?
3. Is the hierarchy stable enough to become a public design commitment?
4. Would a member object or strategy object be simpler?

Inheritance solely to reuse a few lines often creates tighter coupling than a
composed helper.

#### Try it now [Core live] — classify is-a and has-a (4 minutes)

Classify each statement as better modeled by public inheritance, composition,
or neither, with one reason:

1. A `Tower` can be updated and drawn wherever a `GameObject` is expected.
2. A `Monster` has a movement policy.
3. A `Stack` reuses a `vector` for storage but must not expose `insert`.
4. A `Square` derived from `Rectangle` where `SetWidth` also changes height.

<details>
<summary>Reveal solution</summary>

1. Public inheritance: substitutable through the `GameObject` contract.
2. Composition (a strategy member): movement varies independently of type.
3. Composition: private storage hides operations that would break the stack
   contract; public inheritance would expose them.
4. Neither as written: it violates the `Rectangle` postcondition that setting
   the width does not change the height, so it is not substitutable.
This is a design classification with no terminal output.

</details>

---

### Strategy through composition

```cpp
#include <iostream>
#include <memory>
#include <stdexcept>
#include <utility>

struct Point {
  double x;
  double y;
};

class Movement {
 public:
  virtual Point Next(Point current, double seconds) = 0;
  virtual ~Movement() = default;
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

 private:
  std::unique_ptr<Movement> movement_;
};

int main() {
  MovingMonster monster{std::make_unique<HoldMovement>()};
  std::cout << "monster created\n";
  (void)monster;
  try {
    MovingMonster invalid{nullptr};
  } catch (const std::invalid_argument& error) {
    std::cout << error.what() << '\n';
  }
}
```

Terminal output:

```text
monster created
movement is required
```

Monster type and movement policy now vary independently. The monster uniquely
owns its strategy; a shared immutable strategy could instead be borrowed or
shared under an explicit lifetime design.

#### Try it now [Core live] — swap a strategy without changing the owner (5 minutes)

Add a public `Point Step(Point current, double seconds)` to `MovingMonster` that
forwards to `movement_->Next`. For `Linear` (moves `x` by `2 * seconds`) and
`Hold` (returns the current point), predict the results of stepping each monster
from `{1, 1}` by `0.5`, and the effect of `MovingMonster bad{nullptr}`.

<details>
<summary>Reveal solution</summary>

A complete program:

```cpp
#include <iostream>
#include <memory>
#include <stdexcept>
#include <utility>

struct Point {
  double x;
  double y;
};

class Movement {
 public:
  virtual Point Next(Point current, double seconds) = 0;
  virtual ~Movement() = default;
};

class Linear final : public Movement {
 public:
  Point Next(Point current, double seconds) override {
    return {current.x + 2.0 * seconds, current.y};
  }
};

class Hold final : public Movement {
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

int main() {
  MovingMonster runner{std::make_unique<Linear>()};
  MovingMonster statue{std::make_unique<Hold>()};
  const Point moved = runner.Step({1.0, 1.0}, 0.5);
  const Point held = statue.Step({1.0, 1.0}, 0.5);
  std::cout << moved.x << ' ' << moved.y << ' ' << held.x << ' ' << held.y
            << '\n';
  try {
    MovingMonster bad{nullptr};
  } catch (const std::invalid_argument& error) {
    std::cout << error.what() << '\n';
  }
}
```

Terminal output of the two points (`x y` each), then the rejection message:

```text
2 1 1 1
movement is required
```

`Linear` moves to `{2, 1}`; `Hold` stays at `{1, 1}`. `MovingMonster bad{nullptr}`
throws `std::invalid_argument` with `movement is required`, so no monster with
an empty strategy exists and `Step` never has to check for null. The monster
uniquely owns the strategy; its destructor releases it through the virtual
`~Movement`.

</details>

#### Try it now [Extension] — compare a type switch with a swappable strategy (6 minutes)

Both programs below move a monster from `{1, 1}` for `0.5` seconds. Version A
stores a `Kind` and branches on it; version B asks a `Movement` object that the
monster owns. Predict the three printed lines, then answer: to add a flying
movement, which code must change in A, and which in B? What can B do while the
program is running that A's `Kind` approach cannot do without extra branches?

<details>
<summary>Reveal solution</summary>

```cpp
#include <iostream>
#include <memory>
#include <utility>

struct Point {
  double x;
  double y;
};

// Version A: the movement rule is written into one function.
enum class Kind { kRunner, kStatue };

Point StepByKind(Kind kind, Point current, double seconds) {
  if (kind == Kind::kRunner) {
    return {current.x + 2.0 * seconds, current.y};
  }
  return current; /* kStatue */
}

// Version B: the movement rule is an object that the monster owns.
class Movement {
 public:
  virtual Point Next(Point current, double seconds) = 0;
  virtual ~Movement() = default;
};

class Linear final : public Movement {
 public:
  Point Next(Point current, double seconds) override {
    return {current.x + 2.0 * seconds, current.y};
  }
};

class Hold final : public Movement {
 public:
  Point Next(Point current, double) override {
    return current;
  }
};

class Monster {
 public:
  explicit Monster(std::unique_ptr<Movement> movement)
      : movement_{std::move(movement)} {
  }

  Point Step(Point current, double seconds) {
    return movement_->Next(current, seconds);
  }

  void SetMovement(std::unique_ptr<Movement> movement) {
    movement_ = std::move(movement);
  }

 private:
  std::unique_ptr<Movement> movement_;
};

int main() {
  const Point a = StepByKind(Kind::kRunner, {1.0, 1.0}, 0.5);
  std::cout << "A: " << a.x << ' ' << a.y << '\n';

  Monster monster{std::make_unique<Hold>()};
  Point p = monster.Step({1.0, 1.0}, 0.5);
  std::cout << "B (Hold): " << p.x << ' ' << p.y << '\n';

  monster.SetMovement(std::make_unique<Linear>()); /* same monster, new rule */
  p = monster.Step({1.0, 1.0}, 0.5);
  std::cout << "B (Linear): " << p.x << ' ' << p.y << '\n';
}
```

Terminal output:

```text
A: 2 1
B (Hold): 1 1
B (Linear): 2 1
```

In A, `Kind::kRunner` moves `x` by `2 * 0.5 = 1`, giving `{2, 1}`. In B the first
monster holds still, so `{1, 1}` is unchanged; after `SetMovement` the same
object uses `Linear` and returns `{2, 1}`.

To add a flyer, A needs a new `Kind` value and another branch inside
`StepByKind`, and every other function that branches on `Kind` must be found
and edited. B needs one new `Movement` subclass; `Monster` and the code that
calls `Step` are untouched, and the compiler checks the new class against the
`Movement` interface. B can also change an existing monster's rule while the
program runs, because the strategy is a member that can be replaced, whereas a
monster's type cannot change after it is created. This is a design comparison;
the monster class has no movement logic of its own.

</details>

---

### 8. Final-project reading strategy

For an existing game hierarchy:

1. Find the abstract or common base.
2. List virtual functions and their contracts.
3. Find where objects are constructed and who owns them.
4. Trace one update and one draw call through dynamic dispatch.
5. Check whether destruction is virtual.
6. Identify where a composition or strategy would reduce subclass duplication.

#### Try it now [Core live] — read a hierarchy as a contract (4 minutes)

You find `virtual void Update()` in `GameObject`, a `new Monster` stored in a
`std::vector<GameObject*>` that is never deleted, and `~GameObject()` that is not
virtual. List three questions from the reading strategy that expose these
problems, and the repair for each.

<details>
<summary>Reveal solution</summary>

- *Who owns each object?* The raw pointers leak: store
  `std::vector<std::unique_ptr<GameObject>>` (or by value when the type is
  closed).
- *Is destruction virtual?* A nonvirtual base destructor makes deletion through
  `GameObject*` undefined: declare `virtual ~GameObject() = default;`.
- *Where is dispatch traced?* Follow one `Update` call from the loop to the
  override to confirm the base reference or pointer reaches the derived
  behavior. This is a design review; no terminal output.

</details>

---

### Hour 3 architecture review

Choose one repeated type-switch or `dynamic_cast` chain in the project template.
Propose two alternatives: add a virtual operation or introduce a composed
strategy. Evaluate the required substitution, ownership, testability, number of
affected files, and migration risk before choosing.

#### Try it now [Core live] — compare two repairs (6 minutes)

A project function contains
`if (auto* tower = dynamic_cast<Tower*>(p)) { ... } else if (auto* trap = dynamic_cast<Trap*>(p)) { ... }`
to compute an attack. Propose both repairs and decide which one you would choose
for a project with five object types and a new attack rule each week.

<details>
<summary>Reveal solution</summary>

Repair A adds `virtual void Attack(Context&)` to the base so each class
implements its own behavior; the chain disappears and a new type is local, but
adding a new operation touches every class. Repair B introduces an
`AttackPolicy` strategy owned by each object, so an attack can vary without a new
subclass. For many types and new rules every week, a virtual operation or a
policy member is preferable to a growing `dynamic_cast` chain; choose by the
axis that changes. Evaluate substitution (every type can attack?), ownership of
the policy, testability, files changed, and migration risk. This is a design
decision with no output.

</details>

---

### Final-project handoff — Design a thin vertical slice

Because Thursday is Midterm 2, the asynchronous milestone designs—but does not
yet implement—one small object or behavior through the complete runtime path:
construction, ownership/registration, input if needed, update, interaction,
draw, removal, and destruction. Week 13 material is excluded from the exam.

Decide whether the extension is best represented by an existing virtual
interface or a composed strategy. List affected files, ownership edges,
incremental build steps, and test cases. Implementation begins in Week 14. An
LLM may compare designs or review affected files, but the student must reject
suggestions that invent interfaces or bypass the template's actual control
flow.

#### Try it now [Extension] — sketch the slice (6 minutes)

Pick one new tower behavior and list, in order, the construction site, owner,
registration, update, interaction, draw, removal, destruction, affected files,
and one deterministic test.

<details>
<summary>Reveal solution</summary>

A complete sketch names concrete project locations: construction in the scene's
factory function, ownership by the scene container, registration with the update
list, a dispatch through the existing virtual `Update`, interaction through a
borrowed target, draw through the existing draw interface, removal by the
erase-return or mark-then-sweep policy, and destruction at the owner's erase.
The test constructs the object without opening a window and checks one update.
This is a design plan with no terminal output.

</details>

---

## Check yourself

1. Why is `override` more than documentation?
2. Explain object slicing with a concrete example.
3. Why does `unique_ptr<Base>` require a virtual base destructor?
4. Model “monster has movement behavior” using composition.
5. (Optional) Why must a Composite decide between cloning and immutable subtree
   sharing?
6. (Optional) What should a polymorphic factory return, and what does that
   return type say about lifetime?
7. (Optional) When would `variant` be preferable to a virtual hierarchy?

<details>
<summary>Reveal solutions</summary>

1. It makes the compiler verify that a virtual function is really overridden,
   catching changed parameters, missing `const`, or spelling errors.
2. Passing a `Derived` to a function taking `Base` by value copies only the
   `Base` subobject, so the derived data and behavior are lost.
3. Deleting a derived object through a base pointer is undefined unless the base
   destructor is virtual; `unique_ptr<Base>` deletes through `Base*`.
4. Give `Monster` a member `std::unique_ptr<Movement> movement_` and delegate to
   it; swap the strategy without a new monster class.
5. Unique children need cloning to retain an unchanged subtree; an immutable
   shared design can reuse it, but needs cycle and immutability rules.
6. Usually `std::unique_ptr<Base>`: the caller receives ownership of one object
   whose dynamic type is hidden.
7. When the set of alternatives is small and closed and adding operations is the
   common change.

Items 1–7 are design explanations and produce no terminal output.

</details>

---

## Summary

- Public inheritance models substitutable interfaces.
- Virtual dispatch operates through references and pointers.
- Polymorphic bases need a deliberate destruction policy.
- `override`, private state, and ownership-aware containers prevent common bugs.
- Composite treats leaves and branches uniformly through one interface.
- Prefer composition unless run-time substitutability provides real value.

---

## Optional enrichment — Alternative dispatch and composite transformations

The core Composite example covers recursive dispatch and unique ownership. The
following design questions matter when a project also transforms or constructs
heterogeneous trees, but they are outside the three-hour core.

### Alternative dispatch mechanisms

Repeated run-time type tests can signal that a base interface is missing an
operation:

```cpp
#include <cmath>
#include <iostream>
#include <stdexcept>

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
    constexpr double pi = 3.141592653589793;
    return pi * radius_ * radius_;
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

int main() {
  Circle circle{{0.0, 0.0}, 2.0};
  Shape* shape = &circle;

  if (auto* as_circle = dynamic_cast<Circle*>(shape)) {
    std::cout << "circle with area " << as_circle->area() << '\n';
  }
  if (dynamic_cast<Rectangle*>(shape) == nullptr) {
    std::cout << "not a rectangle\n";
  }
}
```

Terminal output:

```text
circle with area 12.5664
not a rectangle
```

`dynamic_cast` safely checks a polymorphic dynamic type. Never use `static_cast`
to downcast unless a separate invariant proves the dynamic type; otherwise the
behavior is undefined.

When the set of alternatives is small and closed, `std::variant` offers
value-based rather than inheritance-based polymorphism:

```cpp
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <variant>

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
    constexpr double pi = 3.141592653589793;
    return pi * radius_ * radius_;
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

using ShapeValue = std::variant<Circle, Rectangle>;

double Area(const ShapeValue& shape) {
  return std::visit([](const auto& value) { return value.area(); }, shape);
}

int main() {
  std::cout << Area(ShapeValue{Rectangle{{0.0, 0.0}, 2.0, 3.0}}) << ' '
            << Area(ShapeValue{Circle{{0.0, 0.0}, 1.0}}) << '\n';
}
```

Terminal output:

```text
6 3.14159
```

A virtual hierarchy makes adding a derived type comparatively local. A variant
makes adding an operation comparatively local and makes each visitor handle all
known alternatives. Neither is universally superior; the design depends on
which axis changes.

#### Try it now [Extension] — compare two dispatch tools (5 minutes)

Given `Shape* sp` that points to a `Circle`, predict the two digits printed by
`dynamic_cast` tests for `Circle*` and `Rectangle*`, and the area printed for
`ShapeValue{Rectangle{{0, 0}, 2, 3}}` through `std::visit`. Which design makes
adding a `perimeter` operation local?

<details>
<summary>Reveal solution</summary>

Terminal output:

```text
10
6
```

`dynamic_cast<Circle*>` succeeds (prints `1`) and `dynamic_cast<Rectangle*>`
returns null (prints `0`). The visit prints `2 * 3 = 6`. A closed `variant` makes
a new operation such as `perimeter` local to one visitor; the virtual hierarchy
makes a new concrete type local. Neither is universally better.

</details>

As a separate extension, a class may implement multiple small pure interfaces
when it truly satisfies independent contracts, for example `Updatable` and
`Drawable`. Avoid implementation-heavy or diamond-shaped inheritance, and keep
one clear ownership path.

Add a `Triangle` to `ShapeValue`. Every `std::visit` operation must compile for
the new alternative, so the compiler exposes incomplete operations. Contrast
this with adding a virtual derived class, which leaves existing virtual-call
consumers unchanged but must implement every pure virtual operation.

---

### Evaluation and transformation are different operations

Evaluation returns a number for one context. A transformation returns a new
model or an explicit failure. With `unique_ptr<Rule>` children, retained
unchanged structure must be cloned; `shared_ptr<const Rule>` can deliberately
reuse immutable subtrees; arena-owned results cannot outlive their arena.

A virtual `clone` operation expresses deep copying for a unique tree but must be
implemented by every concrete type. Sharing avoids some cloning while adding a
stronger immutability and cycle contract.

---

### Factory and operation-axis tradeoffs

A factory can validate an operation and return a polymorphic owner while hiding
the concrete class. RAII owners must clean partial children when validation or
later allocation fails. Draw one leaf and branch construction path and specify
accepted operation, child count, failure behavior, and returned ownership.

A virtual hierarchy makes adding a concrete node comparatively local, while a
new virtual operation affects every derived type. A closed `variant` reverses
that axis: adding a visitor is local, while adding an alternative affects every
visitor.

---

### Composite verification matrix

| Concern | Representative evidence |
|---------|-------------------------|
| Dispatch | leaves and branches exercised through `Rule&` or `Rule*` |
| Construction | invalid tag/arity rejected without leaks |
| Evaluation | nested branches, boundary values, and domain failures |
| Transformation | original remains valid; semantics are preserved |
| Ownership | base-pointer destruction releases every node once |
| Copy/share policy | clones are independent or shared nodes are immutable |

For normalization, idempotence and preservation of evaluation test the public
contract without exposing a particular recursive implementation.

---

## References and source materials

- [Classes III](<https://github.com/htchen/i2p-nthu/blob/master/程式設計二/Classes%20III/README.md>)
- [2025 Week 7 notebook (Colab)](https://colab.research.google.com/drive/1oHBcNeAXt4ZeQJsdG2q4RU5m9Yu_9CCw)
- [2025 Week 14 notebook: `variant` and modern C++ (Colab)](https://colab.research.google.com/drive/1CEwhynoePTk_ZG6pgAxJH4mMqsQsZyzu)
