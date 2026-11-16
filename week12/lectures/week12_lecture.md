# Week 12 Lecture Notes — Ownership, Copying, Moving, and the Rule of Zero

> November 24, 2026 · Source lineage: previous Classes II notes and IntVec
> implementation from the 2025 Week 8/10 notebooks

> Python bridge: [Python Contrast Companion for Week 12](week12_python_companion.md)

---

## Student route

- **Core:** trace one raw owning array through destruction, copy, assignment,
  and move; then replace that manual ownership with a Rule-of-Zero type.
- **Practice:** complete the [Week 12 Buffer exercise](lecture_exercises/week12_ex.md).
  It is a fixed-size teaching type, whereas this note's `IntVec` also demonstrates
  capacity; the ownership rules are the same. Compare with
  [the complete example](examples.cpp) after attempting the starter.
- **Supporting ideas:** strong exception guarantees and shared immutable graphs
  are robustness/design extensions after basic independent-copy behavior works.
- **Python bridge:** use the companion to contrast Python name binding with C++
  copy and move operations.

---

## Learning objectives

By the end of this lecture, you should be able to:

1. Explain destruction, copying, moving, and assignment for an owning class.
2. Diagnose shallow-copy and double-free defects.
3. Implement or deliberately disable special member functions.
4. Apply the Rule of Zero and use smart pointers appropriately.
5. Explain exception-safe resource transfer at a conceptual level.
6. Choose between a uniquely owned tree and a deliberately shared immutable
   object graph when composite operations reuse substructure.

---

## Three-hour plan

| Hour | Main question | In-class production |
|------|---------------|---------------------|
| 1 | Why does an owning class need coordinated lifetime operations? | Trace the previous IntVec representation and destructor |
| 2 | What are the exact semantics of copy, assignment, and move? | Implement/test special members including failure paths |
| 3 | How should production code express ownership with Rule of Zero and smart pointers? | Refactor IntVec and map recursive/final-project lifetimes |

Each hour alternates explanation, lifetime and ownership traces, live coding,
and short practice. Exercises labelled **Core live** belong to the planned
classroom route. Exercises labelled **Extension** may move to the Thursday lab
or independent study when the class needs more time.

### Inline practice routine

For each **Try it now** activity:

1. predict the output, object state, ownership owner, or compiler decision
   before running code;
2. name the owner of every resource and the operation that ends its lifetime;
3. compile valid examples with
   `c++ -std=c++17 -Wall -Wextra -Wpedantic`, and add
   `-fsanitize=address,undefined` when the fragment is meant to expose a
   memory defect;
4. compare the observation with the hidden solution; and
5. explain which behavior is a general ownership principle and which part is
   specific C++ syntax or library support.

Only the question is visible initially. Expand **Reveal solution** after making
an attempt. Every solution identifies whether its text is terminal output, an
object-state/ownership trace, a compile-time diagnostic, or a sanitizer report.
Fragments labelled as defective show a diagnosis; do not copy them into a
program that you intend to keep.

- **Core live:** part of the planned in-class route.
- **Extension:** additional practice for the lab or later review.

The core-live activities total about 19 minutes in Hour 1, 19 minutes in Hour
2, and 19 minutes in Hour 3. The remaining time is for explanation, live
coding, questions, transitions, and a short break.

---

## Hour 1 — Owning representations and deterministic destruction

> **Hour 1 route:** [From C allocation to a C++ owning class](#1-from-c-allocation-to-a-c-owning-class)
> → [Ownership must survive value operations](#2-ownership-must-survive-value-operations)
> → [Shallow-copy failure experiment](#shallow-copy-failure-experiment)
> → [Size, capacity, and growth invariant](#size-capacity-and-growth-invariant)
> → [lifetime trace](#hour-1-lifetime-trace)

Week 8 introduced RAII: an object's lifetime controls a resource. Week 9 made
a class responsible for an invariant, and Week 11 showed that container
mutation is a lifetime event. This week supplies the missing mechanism: what
must a class do when its object *owns* a resource and the language copies,
assigns, moves, or destroys that object?

### 1. From C allocation to a C++ owning class

In C, an owning dynamic array is commonly created with `malloc` and released
with `free`. C++ also has the paired array operations `new[]` and `delete[]`:

```cpp
int* values = new int[count]{};
/* use values[0] through values[count - 1] */
delete[] values;
```

`new int[count]` allocates storage for `count` `int` objects and returns a
pointer to the first one. `delete[]` ends the elements' lifetimes and releases
that exact array allocation. The brackets matter: memory obtained with `new[]`
must be released with `delete[]`, not `delete` or `free`. As with C allocation,
every control-flow path must release the allocation exactly once.

Direct `new[]`/`delete[]` is shown here to expose the ownership mechanism behind
an educational container. Application code should normally use `std::vector`
or another RAII owner. The purpose of `IntVec` is to understand why those
owners require coordinated lifetime operations, not to replace them.
The snippet assumes `count` is a validated nonnegative element count supported
by the implementation; `{}` value-initializes each integer before it is read.

#### Try it now [Core live] — match the release to the allocation (3 minutes)

Assume `int* values = new int[4]{};`. Classify each statement as the correct
release, undefined behavior, or a defect that appears only on a second use:

```cpp
delete[] values;   // (a)
delete values;     // (b)
free(values);      // (c)
delete[] values;   // (d) executed after (a) on the same pointer value
```

<details>
<summary>Reveal solution</summary>

Only (a) is the correct release. (b) uses the single-object form for an array
allocation, and (c) uses the C deallocator for memory obtained from `new[]`;
both are undefined behavior. (d) deletes memory that was already released, so it
is a double release; setting the pointer to `nullptr` after (a) would make a
second `delete[]` harmless but would not fix a second *owner*. This is a
classification; the fragments are not run, and there is no terminal output.

</details>

---

### 2. Ownership must survive value operations

Consider a teaching vector that directly owns a dynamic array:

```cpp
class IntVec {
 public:
  IntVec();
  explicit IntVec(std::size_t size);
  ~IntVec();

  friend void swap(IntVec& left, IntVec& right) noexcept;

 private:
  int* data_ = nullptr;
  std::size_t size_ = 0;
  std::size_t capacity_ = 0;
};
```

The destructor can release the array:

```cpp
IntVec::~IntVec() {
  delete[] data_;
}
```

But the compiler-generated copy constructor copies the pointer value, not the
array. Two objects would then believe they own the same allocation and both
destructors would call `delete[]` on it.

---

### Shallow-copy failure experiment

Before implementing any copy operation, instrument the object and owned pointer
addresses, then run this sequence under AddressSanitizer:

```cpp
IntVec original{3};
IntVec copy = original;  // compiler-generated memberwise copy
```

Predict both objects' `data_` values and the order of destructor calls before
running it. Classify the report as an ownership failure rather than merely a bad
`delete[]`, and state the three legitimate policy choices: deep-copy the
resource, transfer unique ownership, or disable copying. This experiment gives
Hour 1 a concrete failure whose repair motivates Hour 2.

#### Try it now [Core live] — diagnose a shallow copy (4 minutes)

For a class that owns `int* data_` and has only a destructor
(`delete[] data_;`), predict whether `original.data_ == copy.data_`, which
destructor runs first, and what AddressSanitizer reports for:

```cpp
V original{3};
V copy = original;
```

<details>
<summary>Reveal solution</summary>

The compiler-generated copy constructor copies the pointer value, so both
`data_` members are equal and refer to one allocation. At the end of `main`,
`copy` is destroyed first (reverse construction order) and releases the array;
`original` then deletes the same address. AddressSanitizer reports
`attempting double-free` with the stack trace of the second `delete[]`. The root
cause is the missing ownership contract: two objects each believe they are the
only owner. This is a sanitizer diagnosis; the program has no normal terminal
output.

</details>

---

### Size, capacity, and growth invariant

The 2025 IntVec notebook stored begin, logical end, and allocation end pointers.
This version stores a pointer plus counts; both need the same invariant:

```text
0 <= size_ <= capacity_
data_ == nullptr exactly when capacity_ == 0
data_[0 .. size_) contains live values owned by this object
```

```cpp
void IntVec::reserve(std::size_t requested) {
  if (requested <= capacity_) return;

  int* replacement = new int[requested];
  if (size_ != 0) std::copy_n(data_, size_, replacement);
  delete[] data_;
  data_ = replacement;
  capacity_ = requested;
}
```

For a generic element type, use an RAII temporary so an exception during copying
cannot leak. The `int` specialization is a teaching step toward `std::vector<T>`.

#### Try it now [Core live] — classify owner states (4 minutes)

Classify each state as valid or invalid under the invariant above and explain
the first violated line:

| State | `data_` | `size_` | `capacity_` |
|-------|---------|---------|-------------|
| A | `nullptr` | 0 | 0 |
| B | non-null | 5 | 4 |
| C | `nullptr` | 0 | 3 |
| D | non-null | 0 | 4 |

Then predict the state after `reserve(2)` and after `reserve(8)` on state D.

<details>
<summary>Reveal solution</summary>

A is valid and is the empty default state. B violates `size_ <= capacity_`.
C violates `data_ == nullptr` exactly when `capacity_ == 0` because storage was
promised but not owned. D is valid: it owns capacity but has no live elements.
`reserve(2)` returns immediately because `2 <= capacity_`; the state is
unchanged. `reserve(8)` allocates a replacement, copies zero live elements,
deletes the old array, and leaves `size_ == 0` with `capacity_ == 8`. This is an
object-state trace and prints nothing.

</details>

---

### Hour 1 lifetime trace

#### Try it now [Core live] — trace construction, scope exit, and return (8 minutes)

Instrument every constructor and destructor with object address, data address,
size, and capacity. Trace default construction, growth, nested scope exit, and
return-by-value. Separate guaranteed language behavior from optional copy
elision; log count is not the abstraction's contract.

Start with a probe type that logs its own lifetime (names stand in for
addresses) and predict the output:

```cpp
struct Probe {
  explicit Probe(const char* n) : name{n} {
    std::cout << "ctor " << name << '\n';
  }
  Probe(const Probe& o) : name{o.name} {
    std::cout << "copy " << name << '\n';
  }
  Probe(Probe&& o) noexcept : name{o.name} {
    std::cout << "move " << name << '\n';
  }
  ~Probe() {
    std::cout << "dtor " << name << '\n';
  }
  const char* name;
};
Probe Make() { return Probe{"made"}; }

int main() {
  Probe outer{"outer"};
  { Probe inner{"inner"}; }
  Probe made = Make();
  std::cout << "end of scope\n";
}
```

<details>
<summary>Reveal solution</summary>

Terminal output:

```text
ctor outer
ctor inner
dtor inner
ctor made
end of scope
dtor made
dtor outer
```

`inner` is destroyed when its block ends. Under C++17, `return Probe{"made"}`
initializes `made` directly (guaranteed copy elision for a prvalue), so there is
no copy or move line. Destruction at the end of `main` runs in reverse order
of construction: `made`, then `outer`. Do not assume elision for a *named* local
returned from a function; that case is permitted, not guaranteed, so a class
must still be correct when the copy or move runs.

</details>

---

## Hour 2 — Copy, move, assignment, and exception guarantees

> **Hour 2 route:** [The special member functions](#3-the-special-member-functions)
> → [Deep copying](#4-deep-copying)
> → [Construction versus assignment](#construction-versus-assignment)
> → [Moving transfers ownership](#5-moving-transfers-ownership)
> → [Exception-safety levels](#exception-safety-levels)
> → [Aliasing and self-assignment lab](#aliasing-and-self-assignment-lab)

### 3. The special member functions

> **Mechanism study:** implementing a raw owner once exposes the copy and move
> rules. For ordinary production code, prefer standard-library members and the
> Rule of Zero rather than routinely writing all five operations by hand.

The ownership-relevant operations are:

```cpp
IntVec();                                    // default constructor
IntVec(const IntVec& other);                 // copy constructor
IntVec& operator=(const IntVec& other);      // copy assignment
IntVec(IntVec&& other) noexcept;             // move constructor
IntVec& operator=(IntVec&& other) noexcept;  // move assignment
~IntVec();                                   // destructor
```

They are invoked in different contexts:

```cpp
IntVec a{10};
IntVec b = a;             // copy construction
b = a;                    // copy assignment
IntVec c = std::move(a);  // move construction; a remains valid but unspecified
```

`std::move` does not move by itself. It permits overload resolution to select an
rvalue-reference operation that may transfer resources.

#### Try it now [Core live] — name the selected special member (5 minutes)

For a type that logs each special member, name the operation each line runs and
predict the log:

```cpp
Probe a{"a"};
Probe b = a;
Probe c{"c"};
c = a;
Probe d = std::move(a);
d = Probe{"tmp"};
```

<details>
<summary>Reveal solution</summary>

Terminal output (destruction lines omitted):

```text
ctor a
copy a
ctor c
copy= c
move a
ctor tmp
move= a
```

`b = a` in a declaration is copy *construction*. `c = a` assigns into an
existing object, so copy assignment runs. `std::move(a)` selects move
construction for `d`; `a` remains a valid but unspecified object. The prvalue
`Probe{"tmp"}` selects move assignment, after which the temporary is
destroyed. This is an overload-resolution trace; no ownership is transferred by
`std::move` itself.

</details>

---

### 4. Deep copying

```cpp
IntVec::IntVec(const IntVec& other)
    : data_{other.capacity_ == 0 ? nullptr : new int[other.capacity_]},
      size_{other.size_},
      capacity_{other.capacity_} {
  if (size_ != 0) {
    std::copy_n(other.data_, size_, data_);
  }
}
```

Each copy owns a different allocation containing equal values. Be careful with
pointer arithmetic on null pointers. The guard avoids asking the algorithm to
form or use an empty range from `nullptr`.

Copy assignment must handle existing resources and self-assignment. The
copy-and-swap idiom gives a strong structure:

```cpp
void swap(IntVec& left, IntVec& right) noexcept {
  using std::swap;
  swap(left.data_, right.data_);
  swap(left.size_, right.size_);
  swap(left.capacity_, right.capacity_);
}

IntVec& IntVec::operator=(const IntVec& other) {
  IntVec copy{other};
  swap(*this, copy);
  return *this;
}
```

If copying throws, the original object is unchanged. On success, `copy` later
destroys the old allocation.

#### Try it now [Core live] — prove independent ownership (4 minutes)

Build an `IntVec x` with three pushed values `1, 2, 3` (capacity grows 1, 2, 4),
then copy it and change the copy's first element:

```cpp
IntVec y = x;
y[0] = 99;
std::cout << x[0] << ' ' << y[0] << ' ' << (x.data() != y.data()) << ' '
          << y.size() << ' ' << y.capacity() << '\n';
```

Predict the output. Which values are copied, and what does the destination
own afterward?

<details>
<summary>Reveal solution</summary>

Terminal output:

```text
1 99 1 3 4
```

The copy allocates a different array, so changing `y[0]` does not affect `x[0]`
and the pointers differ. The copy constructor copies the `size_` live elements,
not uninitialized spare capacity, and this implementation duplicates the
capacity (`4`) so the copy has room to grow. Both objects can be destroyed
independently, once each.

</details>

---

### Construction versus assignment

| Operation | Destination already owns a resource? | Required behavior |
|-----------|---------------------------------------|-------------------|
| Copy construction | No | allocate and copy from source |
| Copy assignment | Yes | preserve source and replace destination safely |
| Move construction | No | acquire source resource and leave source valid |
| Move assignment | Yes | release destination, acquire source, handle self-move |

Construction creates lifetime; assignment operates within an existing lifetime.
This distinction is why one implementation cannot blindly serve every case.

#### Try it now [Core live] — separate construction from assignment (3 minutes)

Classify each line as copy construction, copy assignment, move construction,
or move assignment, assuming `IntVec a, b;`:

```cpp
IntVec c = a;
b = a;
IntVec d{std::move(b)};
a = IntVec{2};
```

<details>
<summary>Reveal solution</summary>

`IntVec c = a;` is copy construction because it creates `c`. `b = a;` is copy
assignment into an existing object. `IntVec d{std::move(b)};` is move
construction. `a = IntVec{2};` is move assignment from a temporary. The `=` in
a declaration does not mean assignment. This is a classification; no output.

</details>

---

### 5. Moving transfers ownership

```cpp
IntVec::IntVec(IntVec&& other) noexcept
    : data_{other.data_}, size_{other.size_}, capacity_{other.capacity_} {
  other.data_ = nullptr;
  other.size_ = 0;
  other.capacity_ = 0;
}

IntVec& IntVec::operator=(IntVec&& other) noexcept {
  if (this != &other) {
    delete[] data_;
    data_ = other.data_;
    size_ = other.size_;
    capacity_ = other.capacity_;
    other.data_ = nullptr;
    other.size_ = 0;
    other.capacity_ = 0;
  }
  return *this;
}
```

After a move, the source must remain valid and destructible. Its exact value is
usually unspecified unless the class documents something stronger.

Mark resource-transfer moves `noexcept` when true. Standard containers can then
move elements during reallocation without risking loss of the original data.

#### Try it now [Core live] — trace a moved-from owner (4 minutes)

After `IntVec m = std::move(x);` for the three-element `x` above, predict
`x.size()`, `x.capacity()`, whether `x.data()` is null, and `m.size()`. Why is
destroying `x` and `m` safe, and what does `s = std::move(s)` do in the
implementation above?

<details>
<summary>Reveal solution</summary>

Terminal output of `x.size() x.capacity() (x.data()==nullptr) m.size()`:

```text
0 0 1 3
```

The move constructor copied the three members and reset the source to the empty
state, so only `m` owns the array and `x` deletes a null pointer. Self-move
assignment is guarded by `this != &other`; without the guard, `delete[] data_`
would destroy the array before it was taken, leaving a dangling pointer. A
moved-from object is only required to be valid and destructible; this class
documents the stronger empty state.

</details>

---

### Exception-safety levels

> **Supporting robustness model:** know that operations must preserve invariants
> and ownership when they fail. The formal guarantee names and copy-and-swap
> technique are secondary to leak-free, valid state.

- **No-throw guarantee:** operation cannot fail by exception.
- **Strong guarantee:** failure leaves the original observable state unchanged.
- **Basic guarantee:** failure preserves invariants and leaks nothing, but the
  value may change.
- **No guarantee:** even invariants may be lost.

Copy-and-swap commonly provides the strong guarantee. A direct assignment that
deletes old storage before allocating new storage loses the original value when
allocation throws.

#### Try it now [Core live] — choose the guarantee (3 minutes)

Classify this copy assignment by exception-safety level when `new` throws
`std::bad_alloc`, and give a repair:

```cpp
IntVec& IntVec::operator=(const IntVec& other) {
  delete[] data_;
  data_ = new int[other.capacity_];
  std::copy_n(other.data_, other.size_, data_);
  size_ = other.size_;
  capacity_ = other.capacity_;
  return *this;
}
```

<details>
<summary>Reveal solution</summary>

When `new` throws, `data_` still holds the already-deleted pointer, and the
destructor later deletes it again, so even the invariants are lost: **no
guarantee**. Repair it by acquiring the replacement first (copy-and-swap, or
`int* fresh = new int[...]` before `delete[] data_`). If the copy throws, the
original object is untouched, which is the strong guarantee. This is an
exception-path analysis; no output.

</details>

---

### Aliasing and self-assignment lab

Test `value = value`, `value = std::move(value)`, assignment between empty and
nonempty vectors, and copying when capacity exceeds size. Use distinct values to
detect copying uninitialized capacity instead of logical elements. Force an
allocation failure through a teaching hook and verify the promised guarantee.

#### Try it now [Extension] — test the aliasing and boundary cases (8 minutes)

Write checks for each case in the previous paragraph, with the expected result
written before running them.

<details>
<summary>Reveal solution</summary>

| Case | Expected result |
|------|-----------------|
| `value = value` | same size and elements; no self-destruction |
| `value = std::move(value)` | with the `this != &other` guard, state unchanged |
| `empty = nonempty` | `empty` equals the source, with its own allocation |
| `nonempty = empty` | destination becomes size 0; its old array is released |
| source with `capacity_ > size_` | only `size_` elements copied; distinct values catch copying of uninitialized slots |

For example, with `s = {1, 2, 3}`, `s = s;` followed by `s.size()` and `s[0]`
prints `3 1`, and `s = std::move(s);` leaves `s.size()` equal to `3`. Run
these checks under `-fsanitize=address,undefined`; a clean run is evidence of
no leak or double release, not proof of every state. These are state
assertions with no required terminal output until the program defines it.

</details>

---

## Hour 3 — Rule of Zero, smart pointers, and project ownership

> **Hour 3 route:** [Rule of Three, Five, and Zero](#6-rule-of-three-five-and-zero)
> → [Smart pointers encode ownership](#7-smart-pointers-encode-ownership)
> → [Unique ownership in a tree](#unique-ownership-in-a-tree)
> → [Explicitly disable unsupported operations](#8-explicitly-disable-unsupported-operations)
> → [Ownership in the final project](#9-ownership-in-the-final-project)
> → [final-project audit](#hour-3-final-project-audit)

### 6. Rule of Three, Five, and Zero

- **Rule of Three:** if a class needs a custom destructor, copy constructor, or
  copy assignment, it probably needs all three.
- **Rule of Five:** in modern C++, also make a deliberate move-constructor and
  move-assignment decision.
- **Rule of Zero:** prefer members that already manage resources so your class
  needs none of these custom operations.

The best production `IntVec` representation is usually:

```cpp
class IntVec {
 public:
  /* domain-specific operations */

 private:
  std::vector<int> values_;
};
```

Now generated copy, move, assignment, and destruction have the correct meaning.
We implement a raw owning class once to understand the mechanism, then prefer
the Rule of Zero.

#### Try it now [Core live] — let the member own the resource (4 minutes)

For `struct Holder { std::vector<int> v; };`, predict the output and say which
special members were written by hand:

```cpp
Holder h1{{1, 2, 3}};
Holder h2 = h1;
h2.v[0] = 9;
Holder h3 = std::move(h1);
std::cout << h1.v.size() << ' ' << h2.v[0] << h3.v[0] << '\n';
```

<details>
<summary>Reveal solution</summary>

Terminal output:

```text
0 91
```

`h2` is a deep copy through `vector`'s copy constructor, so changing `h2.v[0]`
leaves `h3.v[0]` as `1`. The move transferred the vector's storage to `h3` and
left `h1.v` empty (the standard leaves it valid but unspecified; common
implementations print `0`). No special member was written by hand; the generated
operations call the member's operations. That is the Rule of Zero.

</details>

---

### 7. Smart pointers encode ownership

> **Ownership priority:** use `unique_ptr` for the central one-owner model.
> `shared_ptr` and `weak_ptr` are recognition-level tools for lifetimes that are
> genuinely shared; they are not default replacements for deciding ownership.

```cpp
#include <memory>

auto value = std::make_unique<int>(42);
std::unique_ptr<int> owner = std::move(value);
```

- `std::unique_ptr<T>`: exactly one owner; movable, not copyable.
- `std::shared_ptr<T>`: shared ownership using reference counting.
- `std::weak_ptr<T>`: observes a shared object without keeping it alive.

Do not use `shared_ptr` as a default replacement for deciding ownership. It has
run-time overhead and cycles of shared owners leak unless broken with `weak_ptr`.

Borrow with `T&`, `const T&`, or a non-owning `T*` according to nullability.
Ownership and access are different questions.

#### Try it now [Core live] — move unique ownership (4 minutes)

Predict the output, then identify which line would not compile:

```cpp
auto a = std::make_unique<int>(42);
auto b = std::move(a);
std::cout << (a == nullptr) << ' ' << *b << '\n';
auto c = b;
```

<details>
<summary>Reveal solution</summary>

Terminal output of the `cout` line (remove the last line before running):

```text
1 42
```

`std::move(a)` moves ownership into `b`, leaving `a` null. `auto c = b;` is a
compile-time error (`use of deleted function ... unique_ptr(const unique_ptr&)`)
because copying would create two owners of one object. Transfer ownership with
`std::move` or borrow the pointee with `b.get()` or `*b`.

</details>

---

### Unique ownership in a tree

```cpp
struct Node {
  int value;
  std::unique_ptr<Node> left;
  std::unique_ptr<Node> right;
};

auto root = std::make_unique<Node>();
root->value = 10;
root->left = std::make_unique<Node>();
```

Recursive destruction is automatic. The type is movable but not copyable unless
deep copy is explicitly implemented. Search functions can return `Node*` or
`const Node*` as borrowers while the tree retains ownership.

#### Try it now [Core live] — separate owner from borrower (4 minutes)

With a tree of `10` whose left child is `5`, and a function
`const Node* Find(const Node* node, int value)` that returns `nullptr` when the
value is absent, predict the output and say who owns the returned node:

```cpp
const Node* found = Find(root.get(), 5);
std::cout << (found ? found->value : -1) << ' '
          << (Find(root.get(), 7) == nullptr) << '\n';
```

<details>
<summary>Reveal solution</summary>

Terminal output:

```text
5 1
```

`root` owns every node; `found` is a non-owning observer and must not be
deleted. It is valid only while that node remains in the tree, so destroying or
reassigning `root->left` would invalidate it. A null result is an ordinary
absent answer here; `optional` or a reference return would express the same
contract differently.

</details>

---

### 8. Explicitly disable unsupported operations

Some resources cannot sensibly be copied:

```cpp
class Connection {
 public:
  Connection(const Connection&) = delete;
  Connection& operator=(const Connection&) = delete;
  Connection(Connection&&) noexcept = default;
  Connection& operator=(Connection&&) noexcept = default;
};
```

Compile-time rejection is better than an accidental shallow copy.

#### Try it now [Core live] — read the generated contract (3 minutes)

Assume the `Connection` class above also declares `Connection() = default;`.
Which lines compile?

```cpp
Connection a;
Connection b = a;
Connection c = std::move(a);
std::vector<Connection> pool;
pool.push_back(Connection{});
```

<details>
<summary>Reveal solution</summary>

`Connection a;` compiles because the default constructor was declared
explicitly; declaring a copy constructor would otherwise suppress the implicit
one. `Connection b = a;` is rejected because the copy constructor is
deleted. `std::move(a)` selects the defaulted move constructor and compiles.
`pool.push_back(Connection{})` compiles because the rvalue argument can use the
move constructor. This is a compile-time classification; no output.

</details>

---

### 9. Ownership in the final project

For each game object, answer:

- Which subsystem owns it?
- Is its lifetime scoped, unique, or shared?
- Which references are only observers?
- What happens when a scene changes or an entity is removed?
- Can a callback outlive the object it captures?

The demo may ask you to trace one object's creation, registration, use, removal,
and destruction through the multi-file codebase.

#### Try it now [Core live] — classify project ownership (4 minutes)

Classify each design as a sound owner, a sound borrower, or a defect, and give a
one-line repair for each defect:

1. `std::vector<Monster*> monsters;` filled by `new Monster` and never deleted.
2. `std::vector<std::unique_ptr<Monster>> monsters;` owned by the scene.
3. A tower stores `Monster* target` for the current frame only.
4. A timer callback captures `[&monster]` and fires after the scene is cleared.

<details>
<summary>Reveal solution</summary>

1. Defect: raw owning pointers leak, and deleting elsewhere risks double release.
   Use `unique_ptr` elements, or store monsters by value in a `vector`.
2. Sound owner: the scene is the single owner and destruction is automatic.
3. Sound borrower, provided the pointer is cleared or revalidated before the
   monster can be removed.
4. Defect: the callback holds an alias that outlives the object. Capture an ID
   and look it up when the callback fires, or cancel the callback in the
   monster's removal path.
This is an ownership classification with no terminal output.

</details>

---

### Hour 3 final-project audit

#### Try it now [Extension] — audit one ownership path (8 minutes)

Choose one tower, monster, scene, and asset. For each, record owner type,
creation site, transfers, borrowers/callbacks, removal event, and destruction
site. Flag raw owning pointers, reference captures that may outlive objects, and
`shared_ptr` without genuine shared lifetime. Propose the smallest Rule-of-Zero
or `unique_ptr` improvement and describe its integration risk.

<details>
<summary>Reveal solution</summary>

A complete audit names evidence for each object:

| Object | Owner type | Creation site | Borrowers | Removal event | Destruction site |
|--------|-----------|---------------|-----------|---------------|------------------|
| tower | scene `vector<unique_ptr<Tower>>` | `Scene::AddTower` | monster targeting | player sells tower | owner's erase |
| monster | wave manager | spawn function | towers, UI | health reaches zero | after the update pass |
| scene | game loop | scene switch | none | next scene request | scope exit |
| asset | resource cache | first load | sprites | cache clear | cache destructor |

Flag raw owning pointers, reference captures, and `shared_ptr` used without
shared lifetime. The smallest improvement is usually replacing one owning raw
pointer with `unique_ptr` and clearing observer pointers in the removal path;
the integration risk is a borrower that outlives the removed object. This is a
design trace with no fixed terminal output.

</details>

In Thursday's lab, turn the ownership map into one bounded improvement. Carry it
through construction, observation, removal, cleanup, tests, and sanitizer
verification without attempting a repository-wide pointer rewrite. This Week
12 material is included in the Midterm 2 scope; Week 13 material is
excluded because it is first presented two days before the exam.

---

## Check yourself

1. Why does memberwise copying fail for an owning raw pointer?
2. What must be true of a moved-from object?
3. Why can `noexcept` affect vector reallocation?
4. When is `unique_ptr` better than `shared_ptr`?
5. (Optional) Why can reusing a raw child pointer make ownership ambiguous?
6. (Optional) When is immutable subtree sharing preferable to deep cloning?
7. Refactor a raw owning member to satisfy the Rule of Zero.

<details>
<summary>Reveal solutions</summary>

1. Memberwise copy duplicates the pointer value, so two objects own one
   allocation and both release it.
2. It must be valid and destructible; assignment and reassignment must work.
   Its exact value is unspecified unless the class documents more.
3. `std::vector` can move elements only when the move cannot throw; otherwise
   it copies to preserve the strong guarantee while reallocating.
4. Use `unique_ptr` when there is one owner, which is the default; `shared_ptr`
   is for lifetimes that are genuinely shared.
5. A raw child pointer does not say whether the parent deletes it, shares it,
   or only borrows it.
6. Immutable subtrees can be shared when no transformation mutates them and
   cycles are impossible or broken with `weak_ptr`.
7. Replace `int* data_; size_t size_;` with `std::vector<int> values_;` and
   delete the destructor and the copy and move operations; the generated ones
   then have the correct meaning.

Items 1–7 are ownership explanations and produce no terminal output.

</details>

---

## Summary

- Destruction alone is insufficient when an owning object can be copied.
- Deep copy duplicates a resource; move transfers it and resets the source.
- Special member functions collectively define value and ownership semantics.
- The Rule of Zero delegates resource management to proven member types.
- Smart pointers express ownership; references and raw pointers commonly borrow.
- Recursive structures need an explicit ownership model before transformations
  are implemented.

---

## Optional enrichment — Shared graphs and composite construction

This section preserves the advanced ownership comparison for project design and
Week 13 preparation, but it is outside the three-hour core.

### Recursive composites: tree or shared graph?

A composite model may contain leaf objects and branch objects whose children
share one abstract interface. Evaluation merely borrows children, but
destruction, copying, and transformations force an ownership decision:

1. **Unique tree:** each parent uniquely owns its children; retained results
   require cloning or moving subtrees.
2. **Shared immutable graph:** immutable nodes may be reused deliberately, but
   cycles must be impossible or broken with weak references.
3. **Borrowed graph:** an external arena owns nodes and must outlive all borrows.

Do not combine owning raw child pointers with ad hoc subtree reuse. A raw pointer
is appropriate only after ownership is established elsewhere.

---

### Exception-safe construction and private factories

Build children into RAII owners before publishing a parent. If later allocation
or validation throws, already constructed smart pointers release their subtrees.
Because `std::make_unique` performs construction inside a library template, it
cannot directly invoke a private constructor merely because the call originates
in a class factory. Prefer the smallest design that preserves the invariant: a
public constructor, named free factory, controlled construction token, concrete
value return, or a carefully implemented class factory.

---

### Ownership design exercise and cycles

For a scoring-rule tree with literal, input, unary, and binary nodes, draw both
the unique-tree and shared-immutable representations. Mark which subtrees a
non-mutating transformation must clone, may share, or may only borrow. Then add
one parent observer and decide whether it must be a `weak_ptr`; a cycle of
`shared_ptr` owners prevents reference counts from reaching zero.

#### Try it now [Extension] — decide clone, share, or borrow (6 minutes)

For `Add(Literal(2), Input("x"))`, decide for a non-mutating `Simplify`
transformation which subtrees are cloned, shared, or borrowed in each model.

<details>
<summary>Reveal solution</summary>

In a unique tree, `Simplify` returns a new owning tree: unchanged subtrees must
be cloned (or moved if the old tree is consumed), and the old tree is borrowed
only during traversal. In a shared immutable graph, unchanged subtrees can be
shared by `shared_ptr<const Node>` and only changed nodes are rebuilt. A
`parent` link must be a `weak_ptr` (or a raw borrower owned elsewhere), because
a parent-to-child owner plus a child-to-parent owner is a cycle that is never
freed. This is a design comparison; no output.

</details>

---

## References and source materials

- [Classes II](<https://github.com/htchen/i2p-nthu/blob/master/程式設計二/Classes%20II/README.md>)
- [2025 Week 8 notebook (Colab)](https://colab.research.google.com/drive/1qkDyeCDzzislM1BN8XSoUJxiomuT3cv8)
- [2025 Week 10 notebook (Colab)](https://colab.research.google.com/drive/1WzsdyfHgyjojg6DsJm_NH5pANk2GB18t)
