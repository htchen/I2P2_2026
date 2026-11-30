# Week 13 Lecture Exercises: Runtime Polymorphism

[Starter code](week13_starter.cpp)

The lecture's `Shape` and scoring `Rule` hierarchies and this starter's numeric
`Function` hierarchy use the same leaf/interface/branch pattern. The second
domain lets you check that the dispatch and ownership reasoning transfers
instead of depending on shape-specific names.

## Hour 1 — Substitution contract

The starter already supplies the abstract `Function` contract. Complete the
`Constant::Eval` and `Variable::Eval` overrides, call them through base
references, and explain what each `override` asks the compiler to verify.
Then deliberately break one override (omit `const` or change `double` to
`int`), read the compiler error, and repair it. Write down the contract that
every `Function` must keep: for example, evaluating twice with the same `x`
returns the same value.

## Hour 2 — Polymorphic ownership

Complete `MakeSampleFunctions` so a `FunctionList` owns heterogeneous objects
through `std::unique_ptr<Function>`, in the test driver's stated order:
`Constant{0.5}` followed by `Variable`. The virtual destructor is deliberately
already present in the interface. The supplied `Tracked` class counts its own
destructions, and the final starter check proves that deleting through
`Function*` reaches the derived destructor. Predict the count, remove
`virtual` from `~Function` in a scratch copy, and explain why the result would
be undefined behavior rather than a smaller count.

## Hour 3 — Composition through the same interface

Complete `Sum::Eval`, `Product::Eval`, and `Negate::Eval`. Each branch owns its
children through `unique_ptr<Function>` and is itself a `Function`, so callers
can evaluate a leaf or an entire expression through the same interface. Draw
the ownership tree for `(x + 4) * -x`, evaluate it through a base reference,
and explain why `unique_ptr` plus the virtual destructor releases the complete
tree. Also explain why each constructor rejects a null child instead of leaving
`Eval` to check.

The lecture's `std::variant` section is optional enrichment. If it is assigned,
translate the two leaf cases to a closed `variant` as a separate extension; it
is not a hidden requirement of this core starter.

## Compile and verify

From the repository root:

```sh
c++ -std=c++17 -Wall -Wextra -Wpedantic \
  week13/lectures/lecture_exercises/week13_starter.cpp -o /tmp/week13_starter
/tmp/week13_starter
```

Before the TODOs are complete, the program reports the first failed check. After
every TODO is correct, the final line is
`all Week 13 starter checks passed`. Then inspect
[`../examples.cpp`](../examples.cpp): it contains the completed hierarchy and
assembles every lecture fragment into eight labelled sections. Compile it with
`-fsanitize=address,undefined` once and confirm there is no sanitizer report.
Its section 6 output is `lit 2 in lit 3 14`, and its section 8 holds the
optional `dynamic_cast` and `variant` comparison.
