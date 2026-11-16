# Week 11 Lecture Exercises: Templates and the Standard Library

[Starter code](week11_starter.cpp)

## Hour 1 — Template requirements

Implement `Maximum` for any type with a usable `<`. Write the requirement in a
comment beside the template. In a scratch file, instantiate it with `int`,
`std::string`, and a type that provides only `==`; classify the compile-time
diagnostic and identify the first failed expression. Then generalize one
`vector<int>` loop to an iterator pair and list the minimum iterator and
element operations.

## Hour 2 — Iterators and invalidation

Predict whether saved iterators, pointers, and references remain valid after
`vector::push_back` with and without spare capacity, `vector::erase`, and
`list::erase`. Verify the rules from documentation, never by dereferencing a
handle you expect to be invalid. Rewrite one loop that erases while iterating
so it uses the iterator returned by `erase`.

## Hour 3 — Algorithms, maps, and absence

1. Implement `CountEqual` for a sorted iterator range using `std::lower_bound`
   and `std::upper_bound`. State the sorted-range precondition and complexity.
   Test an empty range, a missing key, and duplicates.
2. Return `std::optional<std::size_t>` from `FindIndex` rather than using a
   magic index. Test index `0` and an absent key so both branches run.
3. Implement `EraseNegative` with the erase-remove pattern.
4. Implement `RankWords`: count with a `map`, copy into a `vector`, and sort by
   descending count and then ascending spelling.

## Compile and verify

From the repository root:

```sh
c++ -std=c++17 -Wall -Wextra -Wpedantic \
  week11/lectures/lecture_exercises/week11_starter.cpp -o /tmp/week11_starter
/tmp/week11_starter
```

Before the TODOs are complete, the program reports the first failed check. After
every TODO is correct, the final line is
`all Week 11 starter checks passed`. `CountEqual` requires a sorted range and at
least forward iterators; the invalidation audit remains a written trace. Compare
afterward with [`../examples.cpp`](../examples.cpp), whose output is:

```text
max = 8 bee
count = 3
index = 4
7 is absent
kept 3: 3 4 9
to:3 be:2 not:1 or:1 
```
