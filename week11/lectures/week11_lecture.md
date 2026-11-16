# Week 11 Lecture Notes — Templates, Containers, Iterators, and Algorithms

> November 17, 2026 · Source lineage: previous template and standard-library
> notes plus the 2025 Week 11 and Week 14 notebooks

> Python bridge: [Python Contrast Companion for Week 11](week11_python_companion.md)

---

## Student route

- **Core:** instantiate one function template, use a `vector` iterator range,
  trace invalidation, and compose `lower_bound`/`upper_bound` with an explicit
  sorted-range precondition.
- **Practice:** work through the inline **Try it now** activities, then complete
  the [Week 11 exercise](lecture_exercises/week11_ex.md) before comparing with
  [the complete example](examples.cpp).
- **Reference material:** the full container survey is a selection guide. Do not
  try to memorize every member function; learn which operation and invalidation
  guarantee a problem requires.
- **Python bridge:** use the companion to compare generic algorithms, while
  remembering that C++ iterator validity is an explicit program obligation.

---

## Learning objectives

By the end of this lecture, you should be able to:

1. Write a small function or class template.
2. Select a standard container from its operations and complexity.
3. Use iterators as a range abstraction.
4. Compose algorithms with lambdas instead of rewriting loops.
5. Represent an expected missing result with `std::optional`.
6. Recognize iterator invalidation and accidental insertion into a map.
7. Use `lower_bound`, `upper_bound`, and `equal_range` with a consistent
   ordering and interpret their iterator results.

---

## Three-hour plan

| Hour | Main question | In-class production |
|------|---------------|---------------------|
| 1 | How do templates state operations required from a type? | Generalize concrete functions and diagnose instantiation errors |
| 2 | Which container and iterator guarantees fit a workload? | Select representations and trace invalidation |
| 3 | How do algorithms, maps, and optional results form a solution? | Implement and benchmark a frequency/ranking pipeline |

Each hour alternates explanation, compile-time or object-state traces, live
coding, and short practice. Exercises labelled **Core live** belong to the
planned classroom route. Exercises labelled **Extension** may move to the
Thursday lab or independent study when the class needs more time.

### Inline practice routine

For each **Try it now** activity:

1. predict the output, compiler decision, iterator position, or handle
   validity before running code;
2. state which operation, ordering, or iterator category the code requires;
3. compile valid examples with
   `c++ -std=c++17 -Wall -Wextra -Wpedantic`;
4. compare the observation with the hidden solution; and
5. explain which behavior is a general library contract and which part is
   specific C++ syntax.

Fragments assume the standard headers that the nearby code shows (for example
`<algorithm>`, `<numeric>`, `<map>`, and `<optional>`) and use `std::` names
explicitly.

Only the question is visible initially. Expand **Reveal solution** after making
an attempt. Every solution identifies whether its text is terminal output, a
compile-time diagnostic, a handle-validity trace, or an explanation that the
fragment performs no input/output. Fragments that mention an invalid handle are
traces to read, not programs to run: using such a handle is undefined behavior.

- **Core live:** part of the planned in-class route.
- **Extension:** additional practice for the lab or later review.

The core-live activities total about 19 minutes in each hour. The remaining
time is for explanation, live coding, questions, transitions, and a short
break.

---

## Hour 1 — Compile-time genericity and template requirements

> **Hour 1 route:** [Templates describe families of code](#1-templates-describe-families-of-code)
> → [A small class template](#2-a-small-class-template)
> → [Requirements before C++20 concepts](#requirements-before-c20-concepts)
> → [Function objects and generic lambdas](#function-objects-and-generic-lambdas)
> → [template studio](#hour-1-template-studio)

Earlier lectures used `vector<int>` as a library client. Week 8 introduced
value semantics, references, and range-based traversal; Week 9 showed how a
class protects an invariant and exposes a small `const`-correct interface. Now
we can explain the template mechanism behind the angle brackets and write
generic abstractions ourselves. A template does not replace those class
contracts: each type argument must still supply the operations the template
uses, and each container still documents the invariants it maintains. Week 12 develops copy/move and
smart-pointer ownership; this note relies on ordinary copying and library value
semantics without invoking explicit resource-transfer operations prematurely.

### 1. Templates describe families of code

```cpp
template <typename T>
T Maximum(const T& left, const T& right) {
  return left < right ? right : left;
}
```

The compiler instantiates a version for each used type. The type must support
the expressions required by the template—here, comparison with `<` and copying
the selected result. Returning by value avoids handing the caller a reference
that could outlive a temporary argument.

```cpp
int largest_int = Maximum(3, 8);
std::string largest_word = Maximum(std::string{"ant"}, std::string{"bee"});
```

Templates are compile-time polymorphism. Unlike a virtual call, the concrete
operation is normally known during compilation and can be inlined.

The template definition itself prints nothing. Its observable behavior appears
when a call selects a type for `T`.

#### Try it now [Core live] — predict instantiation and deduction (4 minutes)

Using the `Maximum` template above, classify each call as valid or invalid and
give the printed value for valid calls:

```cpp
std::cout << Maximum(3, 8) << '\n';
std::cout << Maximum(std::string{"ant"}, std::string{"bee"}) << '\n';
std::cout << Maximum<double>(3, 2.5) << '\n';
std::cout << Maximum(3, 2.5) << '\n';
```

Why does the last call fail even though `int` converts to `double`?

<details>
<summary>Reveal solution</summary>

Terminal output of the first three lines (the fourth line prevents the
program from compiling, so remove it before running):

```text
8
bee
3
```

`Maximum<double>(3, 2.5)` names `T` explicitly, so the `int` argument converts
to `double` and the larger value `3` prints as `3`. In `Maximum(3, 2.5)` the
compiler deduces `T` independently from both arguments, obtains `int` from one
and `double` from the other, and finds no single `T`: the error is
`no matching function for call to 'Maximum(int, double)'`. Deduction does not
choose a common type for you.

</details>

---

### 2. A small class template

```cpp
template <typename T>
class Box {
 public:
  explicit Box(const T& value) : value_{value} {
  }

  const T& value() const {
    return value_;
  }

 private:
  T value_;
};
```

Template definitions normally live in headers because a translation unit needs
the definition when instantiating a concrete type.

#### Try it now [Core live] — trace class-template argument deduction (3 minutes)

Predict the type of each variable and whether the code compiles under C++17:

```cpp
Box a{5};
Box<std::string> b{std::string{"tree"}};
std::cout << a.value() << ' ' << b.value() << '\n';
```

Which operation on `T` does `Box` require, and why can `value()` be `const`?

<details>
<summary>Reveal solution</summary>

Terminal output:

```text
5 tree
```

Under C++17, `Box a{5}` deduces `Box<int>` from the constructor argument, and
`b` names its argument explicitly. `Box<T>` requires `T` to be copy
constructible because the constructor copies `value` into `value_`. `value()`
only observes the stored member and returns a `const T&`, so it can be called
on a `const Box<T>` just as in Week 9 member functions.

</details>

Avoid making a template merely to avoid naming the actual abstraction. Generic
code is valuable when multiple types share the same meaningful operation.

---

### Requirements before C++20 concepts

> **Supporting terminology:** in this C++17 course, state the operations a
> template expects and learn to locate the first failed expression. C++20
> `concepts` syntax is outside the required scope.

In C++17, template requirements are implicit in expressions. For `Maximum<T>`,
`left < right` must be valid and usable as a condition. A compiler error may be
long because it reports the failed instantiation path. Read from the first
expression involving your type, not only the final diagnostic line.

State the requirement in a comment beside the template, for example
`// Requires: T is copyable and left < right is contextually bool.`

#### Try it now [Core live] — locate the first failed expression (4 minutes)

Define `struct EqOnly { int v; bool operator==(const EqOnly& o) const { return v == o.v; } };`
and call `Maximum(EqOnly{1}, EqOnly{2})`. Predict the kind of diagnostic, which
line of the template it points at, and the smallest change to the type that
makes the call compile.

<details>
<summary>Reveal solution</summary>

This is a compile-time diagnostic, not terminal output. A typical message is
`no match for 'operator<' (operand types are 'const EqOnly' and 'const EqOnly')`,
located at `left < right` inside `Maximum`. Having `==` does not provide `<`.
Add an ordering operator to the type, for example
`bool operator<(const EqOnly& o) const { return v < o.v; }`, or redesign the
template to accept a comparator argument, as `std::sort` does. Read from the first line naming your
type; the final lines of a long instantiation chain are usually less useful.

</details>

---

### Function objects and generic lambdas

> **Supporting generic technique:** ordinary lambdas used with algorithms are
> common. Generic `auto` parameters and the function-object model explain how
> they work, but are secondary to writing the algorithm call correctly.

An algorithm sometimes needs behavior supplied by its caller. For example,
sorting needs a comparison operation. A **function object** is an object that
can be called with function-call syntax; a **lambda expression** creates a small
unnamed function object at the point where the behavior is needed.

The lambda below has three parts: `[]` is the capture list, the parentheses
declare parameters, and the braced body computes the result. `auto` parameters
make its call operator generic, so the same comparison can be instantiated for
different suitable numeric types.

```cpp
auto absolute_less = [](const auto& left, const auto& right) {
  return std::abs(left) < std::abs(right);
};

std::sort(values.begin(), values.end(), absolute_less);
```

The lambda's call operator is a template. Its comparator must provide a strict
weak ordering; returning `<=` instead of `<` violates the sorting contract.
“Strict weak ordering” means more than returning `false` for equal values:

- **irreflexive:** `less(x, x)` is always `false`;
- **asymmetric:** if `less(a, b)` is `true`, `less(b, a)` is `false`;
- **transitive:** if `a` comes before `b` and `b` before `c`, then `a` comes
  before `c`; and
- values for which neither direction is less form consistent equivalence
  groups.

For example, comparing only a student's grade may make equal-grade students
equivalent. Adding a name tie-breaker refines that group, but the tie-breaker
must be applied consistently. A comparator that changes its answer during the
sort, or creates a cycle such as `a < b`, `b < c`, and `c < a`, violates the
algorithm's precondition.

#### Try it now [Core live] — read the ordering of a generic comparator (4 minutes)

Predict the sorted contents:

```cpp
std::vector<int> values{-3, 1, -2, 0};
auto absolute_less = [](const auto& left, const auto& right) {
  return std::abs(left) < std::abs(right);
};
std::sort(values.begin(), values.end(), absolute_less);
for (int value : values) std::cout << value << ' ';
std::cout << '\n';
```

Why would the output not be predictable if the vector also contained both `1`
and `-1`?

<details>
<summary>Reveal solution</summary>

Terminal output:

```text
0 1 -2 -3 
```

The magnitudes are 3, 1, 2, and 0, so ascending magnitude gives `0, 1, -2, -3`.
`1` and `-1` would be equivalent under this comparator, and `std::sort` is not
stable, so their relative order is unspecified. Use `std::stable_sort` or add a
consistent tie-breaker when equivalent elements must keep a defined order.

</details>

For signed integers, `std::abs(INT_MIN)` is not representable. Restrict the input
domain or compare magnitudes through a checked, wider representation when that
value is possible.

The empty capture list means the lambda uses no local variables from its
surrounding function. When local state is required, capture it deliberately:

```cpp
int threshold = 80;
auto passed = [threshold](int score) { return score >= threshold; };
```

`[threshold]` stores a copy in the function object. `[&threshold]` instead
stores an alias, so the lambda must not outlive `threshold`. Avoid broad `[=]`
and `[&]` captures in teaching code: naming each captured value makes lifetime
and mutation visible.

#### Try it now [Core live] — copy a capture or alias it (4 minutes)

Predict the two printed digits, then say which lambda would be unsafe if it were
returned from the function that owns `threshold`:

```cpp
int threshold = 80;
auto by_value = [threshold](int score) { return score >= threshold; };
auto by_reference = [&threshold](int score) { return score >= threshold; };
threshold = 60;
std::cout << by_value(70) << by_reference(70) << '\n';
```

<details>
<summary>Reveal solution</summary>

Terminal output:

```text
01
```

`by_value` stored a copy of `80` when the lambda was created, so `70 >= 80` is
false. `by_reference` reads the current `threshold`, which is now `60`, so
`70 >= 60` is true. The by-reference lambda must not outlive `threshold`; if it
were returned from the function, it would hold a dangling alias, the same
lifetime problem as returning a reference to a local variable in Week 8.

</details>

---

### Hour 1 template studio

#### Try it now [Extension] — generalize from a vector to an iterator pair (8 minutes)

Generalize `contains`, `print_range`, and `count_if` from `vector<int>` to
iterator pairs. For each, list the minimum iterator and element operations. Use
the exercise to make standard-algorithm contracts explicit.

<details>
<summary>Reveal solution</summary>

```cpp
template <typename InputIt, typename T>
bool Contains(InputIt first, InputIt last, const T& key) {
  for (; first != last; ++first) {
    if (*first == key) return true;
  }
  return false;
}

template <typename InputIt>
void PrintRange(InputIt first, InputIt last) {
  for (; first != last; ++first) std::cout << *first << ' ';
  std::cout << '\n';
}

template <typename InputIt, typename Predicate>
std::ptrdiff_t CountIf(InputIt first, InputIt last, Predicate keep) {
  std::ptrdiff_t count = 0;
  for (; first != last; ++first) {
    if (keep(*first)) ++count;
  }
  return count;
}
```

| Function | Iterator requirement | Element or callable requirement |
|----------|---------------------|---------------------------------|
| `Contains` | single pass: `!=`, `++`, `*` | `*first == key` is valid |
| `PrintRange` | single pass: `!=`, `++`, `*` | `operator<<` accepts the element |
| `CountIf` | single pass: `!=`, `++`, `*` | `keep(*first)` is usable as a condition |

None needs random access, so all three also work with `list` and `set`. The
precondition is that `[first, last)` is a valid range reachable from `first`
by increments. For example, `CountIf` over `{1, 2, 2, 2, 5, 8}` with
`x > 1` returns `5`. This is a contract table plus fragments; the helper
functions print only when `PrintRange` is called.

</details>

---

## Hour 2 — Containers, iterators, complexity, and invalidation

> **Hour 2 route:** [Choose containers by required operations](#3-choose-containers-by-required-operations)
> → [Container-selection scenarios](#container-selection-scenarios)
> → [Iterators represent positions and ranges](#4-iterators-represent-positions-and-ranges)
> → [Iterator invalidation](#5-iterator-invalidation)
> → [Invalidation trace](#invalidation-trace)
> → [Complexity belongs to the interface](#6-complexity-belongs-to-the-interface)
> → [container-and-handle checkpoint](#hour-2-container-and-handle-checkpoint)

### 3. Choose containers by required operations

> **Reference survey:** learn the decision factors and know how to consult the
> table. The required working set is `vector`, `queue`, and associative lookup;
> memorizing every container operation is unnecessary.

| Container | Strengths | Important costs |
|-----------|-----------|-----------------|
| `vector<T>` | contiguous, fast indexing, cache friendly | middle insertion O(n) |
| `deque<T>` | fast insertion at both ends | not one contiguous block |
| `list<T>` | stable iterators, O(1) splice/erase at iterator | no indexing, allocation per node |
| `map<K,V>` | ordered keys, O(log n) operations | tree/node overhead |
| `unordered_map<K,V>` | average O(1) lookup | no order, rehashing, hash requirements |
| `set<T>` | ordered unique values | O(log n) operations |
| `queue<T>` | FIFO interface | intentionally limited access |
| `stack<T>` | LIFO interface | intentionally limited access |

The layout difference explains several performance and validity rules:

```mermaid
flowchart LR
    subgraph vector["vector: one contiguous allocation"]
        direction LR
        v0["element 0<br/>10"] ---|"adjacent"| v1["element 1<br/>20"]
        v1 ---|"adjacent"| v2["element 2<br/>30"]
    end
    subgraph list["list: separately allocated nodes"]
        direction LR
        head["head"] --> n0["10 | next"]
        n0 --> n1["20 | next"]
        n1 --> n2["30 | next"]
        n2 --> null_node["null"]
    end
```

The vector gives indexing and locality because its elements are adjacent. When
that allocation is full, growth may require a different allocation. The list
can reconnect nodes without moving the other node objects, but reaching element
`i` requires following links and each node carries allocation/link overhead.

Default to `vector` unless another container's semantics or complexity solves a
specific need. Do not choose `list` merely because insertions look O(1): finding
the position is still a cost, and locality often dominates.

---

### Container-selection scenarios

#### Try it now [Core live] — choose a representation and defend it (5 minutes)

Choose and defend a representation for an ordered leaderboard, FIFO event queue,
entity table by numeric ID, unique visited puzzle states, stable splice-heavy
sequence, and dense objects updated every frame. Include iteration order,
lookup/insertion complexity, locality, reference stability, and duplicates.

<details>
<summary>Reveal solution</summary>

| Scenario | Reasonable choice | Deciding facts |
|----------|------------------|----------------|
| Ordered leaderboard | `vector` sorted on demand, or `map`/`set` if updated constantly | ranking order is needed; `map` keeps key order in O(log n) |
| FIFO event queue | `queue<T>` (backed by `deque`) | only push-back and pop-front are needed |
| Entity table by numeric ID | `unordered_map<int, T>` or `map` | lookup by key; choose `map` if ID order matters |
| Unique visited states | `unordered_set<State>` or `set<State>` | duplicates rejected; needs a hash or an ordering |
| Splice-heavy stable sequence | `list<T>` | handles to other nodes survive insertion and erasure |
| Dense per-frame objects | `vector<T>` | contiguous memory and best locality |

Other choices are defensible if they state the operation counts and the
reference-stability or ordering requirement. Defaulting to `vector` until a
measured or semantic need says otherwise is a sound rule. This is a design
justification; no terminal output is implied.

</details>

---

### 4. Iterators represent positions and ranges

The half-open range `[first, last)` includes `first` and excludes `last`.

```cpp
auto position = std::find(values.begin(), values.end(), target);
if (position != values.end()) {
  std::cout << "found at " << std::distance(values.begin(), position) << '\n';
}
```

Half-open ranges compose cleanly: an empty range has `first == last`, and two
adjacent ranges can share a boundary.

#### Try it now [Core live] — read half-open ranges (4 minutes)

For `std::vector<int> d{1, 2, 2, 2, 5, 8};` predict the output:

```cpp
auto five = std::find(d.begin(), d.end(), 5);
std::cout << std::distance(d.begin(), five) << '\n';
auto seven = std::find(d.begin(), d.end(), 7);
std::cout << (seven == d.end()) << '\n';
std::cout << std::distance(d.begin() + 2, d.begin() + 2) << '\n';
```

Why is it incorrect to dereference `seven`?

<details>
<summary>Reveal solution</summary>

Terminal output:

```text
4
1
0
```

`5` is at index 4. A failed search returns the `last` iterator, here
`d.end()`, so the comparison prints `1`. A range whose `first` and `last`
iterators are equal is empty, so its distance is `0`. `d.end()` names the
position after the final element, not an element, so dereferencing it is
undefined behavior.

</details>

Iterator categories expose supported movement. A vector iterator supports
random access; a list iterator does not. Generic algorithms express the weakest
category they require.

---

### 5. Iterator invalidation

After a vector reallocates, pointers, references, and iterators to its elements
are invalid. Inserting or erasing can invalidate additional positions even
without reallocation.

```cpp
auto position = values.begin();
values.push_back(42);
/* position may now be invalid */
```

When `size == capacity`, a typical `push_back` cannot place another element in
the old allocation. It obtains a larger allocation, moves or copies the elements,
constructs the new element, and releases the old allocation:

```mermaid
flowchart LR
    iterator["position<br/>identifies an element in A"] --> old["allocation A<br/>[10][20][30]"]
    old -->|"push_back with no spare capacity"| allocate["allocate B"]
    allocate --> moved["allocation B<br/>[10][20][30][42]"]
    moved --> release["release allocation A"]
    release -. "position still names A" .-> invalid["position is invalid"]
```

The invalidation rule follows from which element objects still exist at the
same locations:

| Operation | Handles that remain valid |
|-----------|---------------------------|
| `vector::push_back` without reallocation | existing element handles remain; the old past-the-end iterator does not |
| `vector::push_back` with reallocation | no pointer, reference, or iterator to an element remains valid |
| `vector::insert` without reallocation | handles before the insertion point remain valid |
| `vector::erase` | handles before the erased position remain valid |
| `list::insert` | handles to existing nodes remain valid |
| `list::erase` | only handles to erased nodes become invalid |
| `map::insert` | existing iterators and references remain valid |
| `map::erase` | only handles to erased elements become invalid |

Read the operation's invalidation rules. A valid iterator is a lifetime and
ownership claim just as a valid C pointer is. Use indices when a vector mutation
may relocate storage and the index remains meaningful, or reacquire the iterator
after mutation.

The standard erase idiom also repairs the loop iterator, because `erase`
returns the iterator following the removed element:

```cpp
for (auto it = values.begin(); it != values.end();) {
  if (*it % 2 == 0) {
    it = values.erase(it);
  } else {
    ++it;
  }
}
```

#### Try it now [Core live] — repair the loop iterator (4 minutes)

For `values = {1, 2, 3, 4, 5, 6}`, predict the remaining contents. Then explain
why this common loop is wrong:

```cpp
for (auto it = values.begin(); it != values.end(); ++it) {
  if (*it % 2 == 0) values.erase(it);
}
```

<details>
<summary>Reveal solution</summary>

Terminal contents after the correct loop: `1 3 5`.

`erase(it)` invalidates `it` (and every position at or after it), but the loop
then increments the invalid `it`: undefined behavior. The correct loop assigns
`it = values.erase(it)` and increments only in the branch that did not erase,
so it never skips the element that moves into the erased slot. This is a
handle-validity trace; the fragment itself prints nothing.

</details>

---

### Invalidation trace

#### Try it now [Core live] — mark the surviving handles (6 minutes)

For a vector with size 3 and capacity 5, take iterators to all elements, then
push a fourth element, insert at index 1 without reallocation, push a sixth
element with reallocation, and erase index 2. Mark valid handles after each
operation. Repeat for `list` and `map` and compare their guarantees.

<details>
<summary>Reveal solution</summary>

Start with `vector{10, 20, 30}`, capacity 5, and handles `p0`, `p1`, `p2` to
the three elements.

| Step | Vector state | Valid handles |
|------|--------------|---------------|
| `push_back(40)`, no reallocation | `10 20 30 40` | `p0`, `p1`, `p2` remain valid; the old `end()` does not |
| `insert` at index 1, size 4 to 5, no reallocation | `10 x 20 30 40` | only `p0` (before the insertion point) remains valid; `p1`, `p2` are invalid |
| `push_back` with size equal to capacity | new allocation | every handle is invalid, including `p0` |
| `erase` index 2 (on fresh handles) | elements shift down | only handles before index 2 remain valid |

A `list` is different: `insert` invalidates nothing, and `erase` invalidates
only the erased node's handles. A `map` has the same node-based guarantee for
`insert` and `erase`. Do not dereference a handle to check these rules, because
that is undefined behavior. This is a handle-validity trace.

</details>

---

### 6. Complexity belongs to the interface

For an ordered map, lookup is O(log n). For an unordered map, lookup is average
O(1) but worst-case O(n). `lower_bound` on a sorted vector is O(log n), but
inserting into the middle is O(n). A good design considers the whole workload:
build frequency, query frequency, ordering requirements, and memory overhead.

The standard library specifies both semantics and complexity. Use those
guarantees instead of assuming an internal implementation.

#### Try it now [Extension] — price one workload (3 minutes)

A program builds a `vector<int>` of 100,000 sorted keys once, then answers
1,000,000 membership queries and no later insertions. Compare a linear
`std::find` per query, `std::binary_search` on the vector, and an
`unordered_set`.

<details>
<summary>Reveal solution</summary>

A linear scan costs O(n) per query, about 10^11 comparisons in total.
`binary_search` on the sorted vector costs O(log n) per query and needs no
extra memory. An `unordered_set` is average O(1) per query after an O(n)
build, with extra memory and a worst case of O(n). With no insertions after
the build, the sorted vector is simple and fast; the hash set is justified if
benchmarks on the real data show it wins. Count both build and query costs.
This is a complexity argument; no output is implied.

</details>

---

### Hour 2 container-and-handle checkpoint

#### Try it now [Extension] — verify a prediction without using a dead handle (8 minutes)

Choose a container for a supplied workload, then mark every iterator, pointer,
and reference that survives each proposed mutation. State both the operation's
complexity and its invalidation rule before running the program.

<details>
<summary>Reveal solution</summary>

A safe way to test a prediction is to compare an index or a copied value, not
to dereference a handle you expect to be invalid:

```cpp
#include <iostream>
#include <iterator>
#include <list>

int main() {
  std::list<int> nodes{10, 20, 30};
  auto first = nodes.begin();
  auto second = std::next(first);
  nodes.erase(second);
  std::cout << *first << ' ' << nodes.size() << '\n';
}
```

Terminal output:

```text
10 2
```

`first` still names the same node after erasing a different node, and the list
has two elements. For a vector, record `v.capacity()` before and after a
mutation and compare `v.data()` addresses by value only; never dereference an
iterator to prove it is invalid.

</details>

---

## Hour 3 — Algorithms, associative containers, and solution pipelines

> **Hour 3 route:** [Algorithms separate traversal from intent](#7-algorithms-separate-traversal-from-intent)
> → [Algorithm requirements are compile-time contracts](#algorithm-requirements-are-compile-time-contracts)
> → [Boundary algorithms on partitioned ranges](#8-boundary-algorithms-on-partitioned-ranges)
> → [Comparator and search-key exercise](#comparator-and-search-key-exercise)
> → [The erase-remove pattern](#9-the-erase-remove-pattern)
> → [Maps: lookup versus insertion](#10-maps-lookup-versus-insertion)
> → [Frequency-to-ranking pipeline](#frequency-to-ranking-pipeline)
> → [`optional` makes expected absence explicit](#11-optional-makes-expected-absence-explicit)
> → [integration task](#hour-3-integration-task)

### 7. Algorithms separate traversal from intent

```cpp
#include <algorithm>
#include <numeric>

std::sort(values.begin(), values.end());

int threshold = 10;
auto first_large =
    std::find_if(values.begin(), values.end(),
                 [threshold](int value) { return value >= threshold; });

long long total = std::accumulate(values.begin(), values.end(), 0LL);
```

The initial value selects the accumulation type, so `0LL` avoids accumulating
in `int`. A wider type is still not a proof against overflow; the input contract
must bound the mathematical sum or the program must check it.

Common algorithms include:

- `find`, `find_if`, `count_if`;
- `sort`, `stable_sort`, `lower_bound`, `upper_bound`, `equal_range`;
- `copy`, `transform`, `remove_if`;
- `all_of`, `any_of`, `none_of`;
- `accumulate`.

An algorithm name states intent and centralizes boundary handling. A loop is
still correct when the operation does not fit an algorithm cleanly.

#### Try it now [Extension] — choose the accumulation type (4 minutes)

Predict both outputs, then explain the difference:

```cpp
std::vector<double> values{1.5, 2.5};
std::cout << std::accumulate(values.begin(), values.end(), 0) << '\n';
std::cout << std::accumulate(values.begin(), values.end(), 0.0) << '\n';
```

<details>
<summary>Reveal solution</summary>

Terminal output:

```text
3
4
```

The initial value selects the accumulator's type. With `0`, the accumulator is
an `int`: `0 + 1.5` is stored as `1`, then `1 + 2.5` is stored as `3`. With
`0.0`, the accumulator is a `double` and keeps `4.0`. The same rule is why
`0LL` is used for large integer sums.

</details>

---

### Algorithm requirements are compile-time contracts

`std::sort` requires **random-access iterators** because it must jump through a
range efficiently. It works with `vector`, `deque`, and `array`, but not with
`list`, whose iterators move only one link at a time. A linked list provides its
own member `sort`, which can reorder links without requiring random access:

```cpp
#include <algorithm>
#include <list>
#include <vector>

void DemonstrateSorting() {
  std::vector<int> contiguous{3, 1, 2};
  std::sort(contiguous.begin(), contiguous.end());

  std::list<int> linked{3, 1, 2};
  linked.sort();
  /* std::sort(linked.begin(), linked.end()); would not compile. */
}
```

#### Try it now [Core live] — match algorithm to container (3 minutes)

Which of these compile? Give the reason for each:

```cpp
std::vector<int> v{3, 1, 2};   std::sort(v.begin(), v.end());
std::list<int> l{3, 1, 2};     std::sort(l.begin(), l.end());
std::list<int> m{3, 1, 2};     m.sort();
```

<details>
<summary>Reveal solution</summary>

The first and third compile. The second fails with an error about
`operator-` or random-access requirements, because `std::sort` needs
random-access iterators and a `list` iterator moves one link at a time. This is
a compile-time classification; the compiled lines print nothing.

</details>

An ordered `map` or `set` is already maintained in key order and does not permit
an algorithm to rearrange its keys. When a different order is required—such as
ranking map entries by frequency—copy the records into a sequence with
random-access iterators and sort that sequence. The frequency-to-ranking
pipeline below does exactly this.

---

### 8. Boundary algorithms on partitioned ranges

For an ascending sorted range, the standard algorithms express the same
boundary contracts introduced with C arrays:

```cpp
auto lower = std::lower_bound(values.begin(), values.end(), target);
auto upper = std::upper_bound(values.begin(), values.end(), target);
auto equal = std::equal_range(values.begin(), values.end(), target);
```

- `lower` is the first iterator whose value is not less than `target`;
- `upper` is the first iterator whose value is greater than `target`;
- `equal` returns both boundaries as a pair.

The equal range is `[lower, upper)`. It is empty when the target is absent;
otherwise it contains every equivalent element. Use `std::distance(lower,
upper)` for a generic iterator pair.

#### Try it now [Core live] — compute the boundaries (5 minutes)

For sorted `d{1, 2, 2, 2, 5, 8}`, predict `lower` and `upper` as indices and the
count `upper - lower` for targets `2`, `3`, `9`, and `0`.

<details>
<summary>Reveal solution</summary>

Terminal-style trace (`target: lower_index upper_index count`):

```text
2: 1 4 3
3: 4 4 0
9: 6 6 0
0: 0 0 0
```

For `2`, the block `[1, 4)` holds three equivalent elements. For the absent
`3`, both bounds are the position of the first larger value, so the range is
empty. A target above every value yields `d.end()` (index `6`) for both bounds,
and a target below every value yields index `0`. In every case,
`lower == upper` means that the key is absent.

</details>

 Direct subtraction works only for
random-access iterators such as `vector` iterators.

The precondition is more precisely that the range is partitioned for the
algorithm's comparison, usually because it was sorted with the same strict weak
ordering. Sorting by one key and searching as though another key defined the
order violates the contract even when the data looks mostly sorted.

For random-access iterators, these algorithms use O(log n) comparisons. With a
forward iterator they still use logarithmically many comparisons but may perform
O(n) iterator increments. This is why calling `std::lower_bound` on a linked
list does not create random access; an ordered associative container's member
`lower_bound` can follow its tree structure in O(log n).

---

### Comparator and search-key exercise

Sort a vector of records by `(category, identifier)`. Specify, without writing
a complete query program, the comparator and search key required to find the
half-open block for one category. Explain why a comparator using `<=`, or one
that orders during sort by identifier alone, breaks the boundary precondition.
Test an empty vector, absent key, one match, repeated matches at both ends, and
a key outside the stored range.

#### Try it now [Extension] — design the comparators for a record query (8 minutes)

Write the comparator and the heterogeneous search call for records
`struct Record { int category; int id; };` sorted by `(category, id)`, and use
them to count the records in one category.

<details>
<summary>Reveal solution</summary>

```cpp
bool RecordLess(const Record& left, const Record& right) {
  if (left.category != right.category) return left.category < right.category;
  return left.id < right.id;
}

std::size_t CountCategory(const std::vector<Record>& records, int category) {
  auto lower = std::lower_bound(
      records.begin(), records.end(), category,
      [](const Record& record, int key) { return record.category < key; });
  auto upper = std::upper_bound(
      lower, records.end(), category,
      [](int key, const Record& record) { return key < record.category; });
  return static_cast<std::size_t>(std::distance(lower, upper));
}
```

The data was sorted by `RecordLess`, and both search lambdas consistently ask
only about the leading key, so the sequence is partitioned for them. Note the
different parameter order: for `lower_bound` the element comes first, for
`upper_bound` the value comes first. A `<=` comparator would claim an element is
less than itself, and sorting only by `id` would leave categories scattered, so
no boundary could be found. Test the empty vector, absent key, one match,
repeated matches at both ends, and out-of-range keys; the expected counts are
`0`, `0`, `1`, the full run length, and `0`. This is a design and test plan; it
has no fixed terminal output.

</details>

---

### 9. The erase-remove pattern

`std::remove_if` rearranges retained elements and returns a new logical end; it
does not resize the container.

```cpp
values.erase(std::remove_if(values.begin(), values.end(),
                            [](int value) { return value < 0; }),
             values.end());
```

C++20 adds `std::erase_if(values, predicate)` for supported containers, but the
older form remains important when reading C++17 projects.

#### Try it now [Core live] — separate logical end from size (3 minutes)

For `values = {3, -1, 4, -5, 9}`, predict the index of the iterator returned by
`remove_if` and `values.size()` before the `erase`, then the final contents
and size.

<details>
<summary>Reveal solution</summary>

Trace (not a program output):

```text
returned index: 3
size before erase: 5
after erase: 3 4 9   size 3
```

`remove_if` moves the retained values `3, 4, 9` to the front and returns the new
logical end at index 3. The container still has five elements; the last two are
valid but unspecified. Only the container's `erase(first, last)` changes the
size.

</details>

---

### 10. Maps: lookup versus insertion

```cpp
std::map<std::string, int> frequency;
for (const std::string& word : words) {
  ++frequency[word]; /* deliberate default insertion */
}
```

`operator[]` inserts a missing key. For read-only lookup:

```cpp
auto found = frequency.find(query);
if (found != frequency.end()) {
  std::cout << found->second << '\n';
}
```

Or use `.at(query)` when absence should produce an exception. Do not accidentally
mutate a map while asking whether a key exists.

#### Try it now [Core live] — separate lookup from insertion (4 minutes)

Starting with `std::map<std::string, int> m{{"a", 1}};`, predict the sizes
printed after each step:

```cpp
std::cout << m.size() << ' ';
(void)m["zz"];
std::cout << m.size() << ' ';
auto found = m.find("q");
std::cout << (found == m.end()) << m.size() << ' ';
try { m.at("q"); } catch (const std::out_of_range&) { std::cout << "missing "; }
std::cout << m.size() << '\n';
```

<details>
<summary>Reveal solution</summary>

Terminal output:

```text
1 2 12 missing 2
```

The first size is `1`. `m["zz"]` inserts a default value, so the size becomes
`2`. `find("q")` does not insert: the comparison prints `1` and the size prints
`2`, which together appear as `12`. `at("q")` throws `std::out_of_range`
without inserting, so the final size is still `2`.

</details>

---

### Frequency-to-ranking pipeline

```cpp
std::vector<std::pair<std::string, int>> ranking{frequency.begin(),
                                                 frequency.end()};

std::sort(ranking.begin(), ranking.end(),
          [](const auto& left, const auto& right) {
            if (left.second != right.second) return left.second > right.second;
            return left.first < right.first;
          });
```

The map builds counts; the vector supports ranking by a different order. This is
often clearer than forcing one container to serve incompatible access patterns.
`std::sort` requires random-access iterators, which `vector` provides; the
earlier list example shows the alternative when the data must stay in a list.

Prove the comparator is strict for equal pairs. Then check asymmetry and
transitivity, including records with equal frequencies; checking only
`compare(x, x) == false` is necessary but not sufficient.

#### Try it now [Extension] — build the ranking (5 minutes)

For the words `to be or not to be to`, predict the ranking printed as
`word:count` pairs, in order. Why does `not` precede `or`?

<details>
<summary>Reveal solution</summary>

Terminal output:

```text
to:3 be:2 not:1 or:1 
```

The map counts `be:2`, `not:1`, `or:1`, `to:3`. The comparator sorts by
descending count and breaks the tie by ascending spelling, so `not` precedes
`or`. Because ties are resolved completely, the result does not depend on the
unstable behavior of `std::sort`.

</details>

---

### 11. `optional` makes expected absence explicit

An index such as zero can be a valid answer, so it is a poor “not found”
sentinel. `std::optional<T>` contains either one `T` or no value:

```cpp
#include <iostream>
#include <optional>
#include <vector>

std::optional<std::size_t> FindIndex(const std::vector<int>& values, int target) {
  for (std::size_t index = 0; index < values.size(); ++index) {
    if (values[index] == target) return index;
  }
  return std::nullopt;
}

void ReportIndex(const std::vector<int>& values, int target) {
  if (auto index = FindIndex(values, target)) {
    std::cout << "found at " << *index << '\n';
  }
}
```

Testing an optional as a condition asks whether it contains a value. Dereference
with `*` only after that check; `.value()` instead throws `std::bad_optional_access`
when empty. Use `optional` when absence is an expected result, exceptions when an
operation cannot fulfill its contract, and a richer result type when callers
need distinct failure reasons. The graph lecture will use this distinction for
“no path exists.”

#### Try it now [Core live] — handle both branches (4 minutes)

Using `FindIndex`, predict what `ReportIndex` prints for `{7, 0, 5}` and target
`7`, then for target `9`. Why is `if (auto index = FindIndex(...))` correct even
when the stored index is `0`?

<details>
<summary>Reveal solution</summary>

Terminal output for `ReportIndex` (the definition above prints only for a
found value):

```text
found at 0
```

Target `9` prints nothing, because the optional is empty and the condition is
false. The condition tests whether the optional contains a value, not whether
the contained index is nonzero, so a stored `0` is correctly reported. Writing
`*FindIndex(values, 9)` without the check would be undefined behavior, while
`.value()` would throw `std::bad_optional_access`.

</details>

---

### Hour 3 integration task

#### Try it now [Extension] — solve the whole pipeline (10 minutes)

Read words, normalize case, count with a map/unordered map, remove stop words,
rank by frequency then spelling, and print the top `k`. Test empty input, ties,
repeated punctuation policy, and very large counts. Benchmark ordered versus
unordered counting on supplied data and explain results without overgeneralizing
from one machine.

<details>
<summary>Reveal solution</summary>

A sound decomposition keeps each stage testable:

1. `Normalize(word)` lowercases letters and applies the stated punctuation
   policy; test it without any I/O.
2. `std::map<std::string, int>` or `std::unordered_map` counts words with
   `++counts[word]`, after skipping stop words found in a `std::set`.
3. Copy the pairs to a `vector`, sort with the comparator from the ranking
   section, and print `min(k, ranking.size())` entries.

Edge cases: empty input prints nothing; ties follow the spelling order; `k`
larger than the vocabulary prints every word; counts should use a wide enough
type if the input can be very large. For the benchmark, repeat runs on the same
data and report that the result depends on the machine, hash function, and
input distribution. The pipeline has no fixed terminal output until the input
is fixed.

</details>

---

## Final project connection — Container mutation is a lifetime event

Locate one template loop that updates or removes game objects from a container.
Record the container type, element ownership, mutation operation, invalidated
iterators/references, and destruction point. Then compare three safe designs:
the container's erase-return idiom, erase/remove where appropriate, and a
two-phase mark-then-sweep update. Choose based on the actual container and
whether callbacks or collisions still borrow the object.

#### Try it now [Extension] — audit one mutation loop (6 minutes)

Pick one loop in the project template that removes or appends game objects.
Record the container, mutation, handles that may become invalid, and the safest
of the three designs.

<details>
<summary>Reveal solution</summary>

A complete audit has concrete evidence:

| Question | Evidence |
|----------|----------|
| Container and element type | e.g. `vector<Bullet>` owned by the world |
| Mutation operation | `erase`, `push_back`, or a flag-then-sweep |
| Invalidated handles | iterators, references, or pointers held by callbacks and collision lists |
| Destruction point | where the element object ends its lifetime |
| Safe design | erase-return loop if nothing else borrows; mark-then-sweep if callbacks still hold references |

A loop that appends during iteration over a `vector` can reallocate, so it needs
indexes, a pending list, or a deferred update. This is an ownership and lifetime
trace; no fixed terminal output is implied.

</details>

Thursday's lab turns these contracts into AI-free exam practice followed by a
container-mutation trace in the final-project template. Since this note is in
the Midterm 2 scope, students must be able to state the ordering, range,
complexity, and invalidation rules without AI. AI may review additional tests
only after the student records an independent prediction.

---

## Check yourself

1. What operation does the `Maximum` template require from `T`?
2. Select containers for a FIFO worklist, ordered dictionary, and dense table.
3. Why is `[begin, end)` easier to represent than an inclusive end?
4. Distinguish the results of `lower_bound`, `upper_bound`, and `equal_range`.
5. Why can `std::lower_bound` perform linear iterator movement on a list?
6. What exactly does `map[key]` do when `key` is absent?
7. When should a search return `optional<T>` rather than throw an exception?
8. Identify invalid iterators after a vector insertion in the middle.

<details>
<summary>Reveal solutions</summary>

1. `operator<` between two `T` values, usable as a condition, plus copying the
   chosen result.
2. FIFO worklist: `queue` (or `deque`). Ordered dictionary: `map`. Dense table:
   `vector`.
3. An empty range is `first == last`, adjacent ranges share a boundary, and the
   past-the-end position needs no invalid inclusive element.
4. `lower_bound` is the first element not less than the key; `upper_bound` is
   the first element greater than the key; `equal_range` returns both as a pair.
5. A list iterator moves one link at a time, so the comparison count stays
   logarithmic but the iterator increments can be linear.
6. It inserts a default-constructed value and returns a reference to it.
7. Return `optional` when absence is an expected, ordinary result; throw when the
   operation cannot fulfill its contract.
8. Without reallocation, handles at and after the insertion point are
   invalid; with reallocation, all are invalid.

Items 1–8 are contract explanations and produce no terminal output.

</details>

---

## Summary

- Templates express type-safe compile-time generality.
- Container selection follows operations, guarantees, and data layout.
- Iterators generalize positions and half-open ranges.
- Algorithms expose intent and reduce repeated traversal code.
- Boundary algorithms require a consistently partitioned range and return
  iterators delimiting an equal block.
- `optional<T>` distinguishes an expected missing result from a stored value.
- Mutation can invalidate iterators; complexity and lifetime remain correctness concerns.

---

## References and source materials

- [Classes III: templates and related material](<https://github.com/htchen/i2p-nthu/blob/master/程式設計二/Classes%20III/README.md>)
- [Standard library](<https://github.com/htchen/i2p-nthu/blob/master/程式設計二/week%2012%20Standard%20library/week%2012%20Standard%20library.md>)
- [2025 Week 11 notebook (Colab)](https://colab.research.google.com/drive/1RjtHSu-82v1dQt-p2teRmKwjV9bLlQsK)
- [2025 Week 14 notebook: `optional` and modern C++ (Colab)](https://colab.research.google.com/drive/1CEwhynoePTk_ZG6pgAxJH4mMqsQsZyzu)
