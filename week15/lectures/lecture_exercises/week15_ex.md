# Week 15 Lecture Exercises: Weighted Search and Modern C++

[C++17 starter (Hours 1–2)](week15_starter.cpp) ·
[C++20 starter (Hour 3)](week15_cpp20_starter.cpp)

## Hour 1 — Dijkstra

Complete `ShortestCost` for a directed weighted graph stored as
`graph[u] = {(v, cost), ...}`. Use a `std::priority_queue` of `(cost, vertex)`
pairs ordered with `std::greater`, relax a neighbor when a cheaper route
appears, and skip stale entries when they are popped. Return `std::nullopt`
for an unreachable goal, as Week 14's searches do, and throw
`std::invalid_argument` for an invalid vertex or a negative cost. Check every
edge before the loop: the search stops when the goal is popped, so it may never
expand a bad edge. The driver uses the lecture's trace graph, so the expected
cost `6` can be checked against your hand trace first.

Then complete `MinCrossingTime` for Bridge and Torch. Encode the people on the
far side as bits and add one bit for the torch. One or two people on the torch
side may cross together at the slower person's pace. The driver expects `17`
for `1, 2, 5, 10`, `23` for `2, 4, 5, 10`, `5` for one person, and `2` for
`1, 2`, and requires empty input and nonpositive times to be rejected.

## Hour 2 — Expressive C++17

Implement `Apply(Player&, const Command&)` with `std::visit` and the supplied
`Overloaded` helper. `Move` changes the position, while `Damage` and `Heal`
change health and keep the invariant `0 <= health <= 100`. A negative amount is
invalid input, not a heal disguised as damage.

Replace the body of `AllPositive` with one fold expression that returns `true`
for an empty pack. Finally, complete `RunLengthEncode` in linear time, without
`std::accumulate`, so that `"aaaabbbbbcccc"` becomes
`{{'a', 4}, {'b', 5}, {'c', 4}}` and the empty string produces no runs.

## Hour 3 — C++20

In the C++20 starter, define the `Summable` concept so that `a + b` converts to
`T` and `T{}` provides the starting value, then uncomment the
`static_assert(!Summable<NoPlus>)` line. Implement `Total` and implement
`EvenSquares` as a `filter` then `transform` pipeline. Finally specialize
`std::formatter<Money>` so that `Money{150}` prints `$1.50` and `Money{-5}`
prints `-$0.05`, and uncomment the formatter check.

## Compile and verify

From the repository root:

```sh
c++ -std=c++17 -Wall -Wextra -Wpedantic \
  week15/lectures/lecture_exercises/week15_starter.cpp -o /tmp/week15_starter
/tmp/week15_starter
c++ -std=c++20 -Wall -Wextra -Wpedantic \
  week15/lectures/lecture_exercises/week15_cpp20_starter.cpp \
  -o /tmp/week15_cpp20_starter
/tmp/week15_cpp20_starter
```

The final lines are `all Week 15 C++17 starter checks passed` and
`all Week 15 C++20 starter checks passed`. Use [`../examples.cpp`](../examples.cpp)
and [`../examples_cpp20.cpp`](../examples_cpp20.cpp) afterward for complete
Dijkstra, variant, fold, range, concept, and formatter references.
