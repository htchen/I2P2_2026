# Week 15 Lecture Notes — Weighted Search, Expressive C++17, and C++ Beyond the Course

> December 15, 2026 · Source lineage: the 2025 Week 12–15 problem-solving,
> C++17/20, and "C++ and beyond" notebooks

> Python bridge: [Python Contrast Companion for Week 15](week15_python_companion.md)

---

## Student route

- **Core:** extend Week 14 search to weighted actions with Dijkstra's
  algorithm, use the C++17 vocabulary that has appeared in earlier examples
  (structured bindings, `if` with an initializer, `std::variant` visitors, fold
  expressions, and reductions), and read C++20 ranges, concepts, and
  `std::format` code.
- **Practice:** the [Week 15 exercise](lecture_exercises/week15_ex.md) supplies a
  C++17 starter for Hours 1–2 and a C++20 starter for Hour 3. The
  [C++17 examples](examples.cpp) and [C++20 examples](examples_cpp20.cpp) are
  complete reference programs.
- **Beyond the course:** C++23, calling C++ from Python, OpenMP, and CUDA are
  previews. They show where the course's ownership, invariant, and testing
  habits lead; they are not required for the final project.
- **Python bridge:** use the companion to compare `heapq`, `match`, generators,
  `typing.Protocol`, and `__format__` with their C++ counterparts.

---

## Learning objectives

By the end of this lecture, you should be able to:

1. Model a puzzle with weighted actions and explain why breadth-first search
   cannot minimize total cost.
2. Implement Dijkstra's algorithm with `std::priority_queue`, lazy deletion of
   stale entries, and parent reconstruction.
3. Distinguish copies from references in structured bindings and limit a
   variable's scope with an `if` initializer.
4. Process a closed set of alternatives with `std::variant`, `std::visit`, and
   the overloaded-lambda pattern.
5. Write variadic templates with fold expressions and choose among
   `accumulate`, `reduce`, and `transform_reduce`.
6. Read C++20 range pipelines, concept-constrained templates, and
   `std::format` calls, and explain what each adds over C++17.
7. Describe the ownership and data-copy boundary when C++ is called from
   Python, and why a parallel reduction needs a `reduction` clause.

---

## Three-hour plan

| Hour | Main question | In-class production |
|------|---------------|---------------------|
| 1 | What changes when actions have different costs? | Trace and implement Dijkstra on Bridge and Torch |
| 2 | Which C++17 tools make modern code shorter without hiding contracts? | Rewrite small programs with bindings, visitors, and folds |
| 3 | Where does C++ go after C++17 and outside one process? | Read ranges, concepts, `format`, a Python binding, and a parallel loop |

Week 15 adds the material that the 2025 notebooks taught after graph search.
It ends with a short final project handoff, and Thursday is the integration and
demo-rehearsal lab.

Each hour alternates explanation, prediction, live coding, and short practice.
Exercises labelled **Core live** belong to the planned classroom route.
Exercises labelled **Extension** may move to the lab or independent study when
the class needs more time.

### Inline practice routine

For each **Try it now** activity:

1. predict the output, priority-queue contents, compiler decision, or cost
   before running code;
2. state the invariant or contract involved: what a popped state guarantees,
   what a binding refers to, or which alternatives a visitor must cover;
3. compile valid examples with `c++ -std=c++17 -Wall -Wextra -Wpedantic`
   (Hours 1–2) or `-std=c++20` (Hour 3);
4. compare the observation with the hidden solution; and
5. explain which part is a general algorithm or design idea and which part is
   C++ syntax.

Only the question is visible initially. Expand **Reveal solution** after making
an attempt. Every solution identifies whether its text is terminal output, a
compiler diagnostic, a trace, or a design explanation with no output.

- **Core live:** part of the planned in-class route.
- **Extension:** additional practice for the lab or later review.

The core-live activities total about 19 minutes in Hour 1, 19 minutes in Hour
2, and 19 minutes in Hour 3. The remaining time is for explanation, live
coding, questions, transitions, and a short break.

Every C++ block in this note is a complete program with its own headers and
`main`, so you can copy any one into a file and compile it. Definitions such as
`TorchState`, `Event`, and `IsPrime` are therefore repeated; read the
repetition as the price of a block you can run. Where practical, each `main`
uses an input different from the next **Try it now**, so the prediction still
has to be made by hand.
Nine blocks need more than the C++17 command: Hour 3's six range, concept, and
format programs need `-std=c++20`, the C++23 preview needs a C++23 library, the
OpenMP program needs `-fopenmp` to run in parallel, and the pybind11 module has
no `main` because Python calls it. One block deliberately does not compile (the
`if`-initializer scope error), and its solution quotes the diagnostic. The
same material, assembled once, is [`examples.cpp`](examples.cpp) and
[`examples_cpp20.cpp`](examples_cpp20.cpp).

---

## Hour 1 — From breadth-first to weighted search

> **Hour 1 route:** [Another unweighted puzzle](#1-another-unweighted-puzzle-missionaries-and-cannibals)
> → [When actions have different costs](#2-when-actions-have-different-costs)
> → [Dijkstra's algorithm](#3-dijkstras-algorithm)
> → [Auditing generated code](#auditing-generated-dijkstra-code)
> → [Encoding the torch state](#4-encoding-the-torch-state)
> → [weighted-search lab](#hour-1-weighted-search-lab)

> **Core implementation:** Dijkstra's algorithm on the Bridge and Torch puzzle.
> The missionaries puzzle is a short Week 14 recap that shows the same
> state/successor/goal boundaries before the cost model changes.

Week 14 searched graphs in which every edge cost one step, so the first
discovery of a state was already its cheapest. This hour keeps the Week 14
separation of state, successors, goal test, and search policy, but changes the
policy. Only the worklist and the moment at which a state becomes final differ.

### 1. Another unweighted puzzle: missionaries and cannibals

Three missionaries and three cannibals must cross a river. The boat carries one
or two people and cannot cross empty. On either bank, cannibals may never
outnumber missionaries when at least one missionary is present.

The 2025 notebook stored a state as `vector<int>{m_left, c_left, m_right,
c_right, boat}`. The right-bank counts are derivable, so this version stores
only what is independent and validates the rest:

```cpp
#include <iostream>
#include <map>
#include <optional>
#include <queue>
#include <vector>

struct RiverPuzzle {
  int missionaries;
  int cannibals;
  int boat_capacity;
};

struct RiverState {
  int missionaries_left;
  int cannibals_left;
  bool boat_left;

  bool operator<(const RiverState& other) const {
    if (missionaries_left != other.missionaries_left) {
      return missionaries_left < other.missionaries_left;
    }
    if (cannibals_left != other.cannibals_left) {
      return cannibals_left < other.cannibals_left;
    }
    return boat_left < other.boat_left;
  }
};

bool BankIsSafe(int missionaries, int cannibals) {
  return missionaries == 0 || missionaries >= cannibals;
}

bool IsLegal(const RiverPuzzle& puzzle, const RiverState& state) {
  const int m = state.missionaries_left;
  const int c = state.cannibals_left;
  return m >= 0 && m <= puzzle.missionaries && c >= 0 &&
         c <= puzzle.cannibals && BankIsSafe(m, c) &&
         BankIsSafe(puzzle.missionaries - m, puzzle.cannibals - c);
}

std::vector<RiverState> RiverSuccessors(const RiverPuzzle& puzzle,
                                        const RiverState& state) {
  std::vector<RiverState> result;
  const int direction =
      state.boat_left ? -1 : +1;  // people leave the boat bank
  for (int m = 0; m <= puzzle.boat_capacity; ++m) {
    for (int c = 0; m + c <= puzzle.boat_capacity; ++c) {
      if (m + c == 0) continue;  // the boat cannot cross empty
      const RiverState next{state.missionaries_left + direction * m,
                            state.cannibals_left + direction * c,
                            !state.boat_left};
      if (IsLegal(puzzle, next)) result.push_back(next);
    }
  }
  return result;
}

// Returns the fewest crossings, or no value when the goal is unreachable.
std::optional<int> FewestCrossings(const RiverPuzzle& puzzle) {
  const RiverState start{puzzle.missionaries, puzzle.cannibals, true};
  std::map<RiverState, int> crossings{{start, 0}};  // visited + distance
  std::queue<RiverState> frontier;
  frontier.push(start);
  while (!frontier.empty()) {
    const RiverState current = frontier.front();
    frontier.pop();
    const int count = crossings.at(current);  // present since it was queued
    if (current.missionaries_left == 0 && current.cannibals_left == 0) {
      return count;
    }
    const int next_count = count + 1;
    for (const RiverState& next : RiverSuccessors(puzzle, current)) {
      if (crossings.emplace(next, next_count).second) {  // first discovery
        frontier.push(next);
      }
    }
  }
  return std::nullopt;  // every reachable state was processed
}

void Report(const char* label, const RiverPuzzle& puzzle) {
  const std::optional<int> crossings = FewestCrossings(puzzle);
  std::cout << label << ": ";
  if (crossings) {
    std::cout << *crossings << " crossings\n";
  } else {
    std::cout << "no solution\n";
  }
}

int main() {
  Report("3M 3C, boat 2", {3, 3, 2});
  Report("4M 4C, boat 2", {4, 4, 2});
  Report("3M 3C, boat 3", {3, 3, 3});
}
```

Output:

```text
3M 3C, boat 2: 11 crossings
4M 4C, boat 2: no solution
3M 3C, boat 3: 5 crossings
```

Successors try every boat load `(m, c)` with `1 <= m + c <= capacity`, move it
toward the other bank, flip the boat, and keep only legal results. BFS with a
crossing-count map then returns the fewest crossings: 11 for three of each,
no value (`std::nullopt`) for four of each with a two-person boat, and only 5
when the boat holds three. As in Week 14, an empty `std::optional` means that
the search finished without reaching the goal; `Report` turns it into
`no solution`. [`examples.cpp`](examples.cpp) also reconstructs the 11-crossing
path with a parent map; the Extension at the end of this section builds it.

The loop reads the current count once, before the successor loop. It uses
`at` rather than `[]`: every queued state is already in the map, and if that
invariant were broken, `at` would throw instead of silently inserting a count
of `0`. `emplace` returns a pair whose `.second` is `true` only when `next` was
new. An existing count is never overwritten, so a returning move such as
`(3,1,right)` back to the start cannot replace the start's count `0` with `2`.

![Animated 11-crossing solution for three missionaries and three cannibals with a two-person boat; the left bank goes 3M3C, 3M1C, 3M2C, 3M0C, 3M1C, 1M1C, 2M2C, 0M2C, 0M3C, 0M1C, 0M2C, 0M0C](figures/missionaries_cannibals.svg)

The animation replays that path: each row of the list is one state, and the
boat carries exactly the load that changes the left-bank counts.

Deriving `m_right` from `m_left` removes a whole class of bugs: two stored
fields can disagree, while one stored field and one computation cannot. This is
the Week 9 invariant habit applied to search states.

#### Try it now [Core live] — check the safety rule (4 minutes)

For three missionaries and three cannibals, classify each left-bank state as
legal or illegal: `2M 3C`, `1M 1C`, `3M 1C`, and `1M 0C`. Check *both* banks.

<details>
<summary>Reveal solution</summary>

Design trace, not program output:

| Left bank | Right bank | Legal? | Reason |
|-----------|------------|--------|--------|
| `2M 3C` | `1M 0C` | no | left bank has 2 missionaries and 3 cannibals |
| `1M 1C` | `2M 2C` | yes | both banks balanced |
| `3M 1C` | `0M 2C` | yes | the right bank has no missionaries to endanger |
| `1M 0C` | `2M 3C` | no | the *right* bank is unsafe |

The last state is the reason `IsLegal` checks the derived right bank. Checking
only the bank the boat just left is a common generated-code defect.

</details>

#### Try it now [Extension] — record the crossings (8 minutes)

`FewestCrossings` answers "how many crossings?" but not "which ones?". Change
the search so that the map remembers, for each state, the state it came from.
Return `std::optional<std::vector<RiverState>>` and print every crossing with
its load, its direction, and the left bank. Reuse the Week 14
`ReconstructSteps` pattern, but do not store the load: decide how to compute
it instead.

<details>
<summary>Reveal solution</summary>

Two changes turn the counter into a recorder:

1. The map value becomes the parent, `std::optional<RiverState>`, empty for
   the start. `emplace` still records only a first discovery, which BFS makes
   part of a shortest path.
2. At the goal, `ReconstructPath` follows parents back to the start with an
   optional cursor and reverses the result, exactly as in Week 14.

The load needs no storage. A crossing moves people from one bank to the other,
so the load is the change in the left-bank counts between two consecutive
states. This is the same choice as deriving the right bank: store what is
independent, compute the rest. In Week 14's Water Jugs the two states also
determine the action, but recovering its name means rerunning the fill, empty,
and pour rules, so recording the label there was simpler than deriving it.

```cpp
#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <map>
#include <optional>
#include <queue>
#include <vector>

struct RiverPuzzle {
  int missionaries;
  int cannibals;
  int boat_capacity;
};

struct RiverState {
  int missionaries_left;
  int cannibals_left;
  bool boat_left;

  bool operator<(const RiverState& other) const {
    if (missionaries_left != other.missionaries_left) {
      return missionaries_left < other.missionaries_left;
    }
    if (cannibals_left != other.cannibals_left) {
      return cannibals_left < other.cannibals_left;
    }
    return boat_left < other.boat_left;
  }
};

// Each state maps to the state it was first reached from; the start has none.
using ParentMap = std::map<RiverState, std::optional<RiverState>>;

bool BankIsSafe(int missionaries, int cannibals) {
  return missionaries == 0 || missionaries >= cannibals;
}

bool IsLegal(const RiverPuzzle& puzzle, const RiverState& state) {
  const int m = state.missionaries_left;
  const int c = state.cannibals_left;
  return m >= 0 && m <= puzzle.missionaries && c >= 0 &&
         c <= puzzle.cannibals && BankIsSafe(m, c) &&
         BankIsSafe(puzzle.missionaries - m, puzzle.cannibals - c);
}

std::vector<RiverState> RiverSuccessors(const RiverPuzzle& puzzle,
                                        const RiverState& state) {
  std::vector<RiverState> result;
  const int direction = state.boat_left ? -1 : +1;
  for (int m = 0; m <= puzzle.boat_capacity; ++m) {
    for (int c = 0; m + c <= puzzle.boat_capacity; ++c) {
      if (m + c == 0) continue;
      const RiverState next{state.missionaries_left + direction * m,
                            state.cannibals_left + direction * c,
                            !state.boat_left};
      if (IsLegal(puzzle, next)) result.push_back(next);
    }
  }
  return result;
}

// Follows parents from the goal back to the start, then reverses the path.
std::vector<RiverState> ReconstructPath(const ParentMap& parent,
                                        RiverState goal) {
  std::vector<RiverState> path;
  for (std::optional<RiverState> cursor = goal; cursor;
       cursor = parent.at(*cursor)) {
    path.push_back(*cursor);
  }
  std::reverse(path.begin(), path.end());
  return path;
}

// Returns the states of a shortest solution, or no value if none exists.
std::optional<std::vector<RiverState>> SolveRiver(const RiverPuzzle& puzzle) {
  const RiverState start{puzzle.missionaries, puzzle.cannibals, true};
  ParentMap parent{{start, std::nullopt}};
  std::queue<RiverState> frontier;
  frontier.push(start);
  while (!frontier.empty()) {
    const RiverState current = frontier.front();
    frontier.pop();
    if (current.missionaries_left == 0 && current.cannibals_left == 0) {
      return ReconstructPath(parent, current);
    }
    for (const RiverState& next : RiverSuccessors(puzzle, current)) {
      if (parent.emplace(next, current).second) frontier.push(next);
    }
  }
  return std::nullopt;
}

void PrintSolution(const RiverPuzzle& puzzle) {
  std::cout << puzzle.missionaries << "M " << puzzle.cannibals << "C, boat "
            << puzzle.boat_capacity << ": ";
  const auto path = SolveRiver(puzzle);
  if (!path) {
    std::cout << "no solution\n";
    return;
  }
  const std::vector<RiverState>& states = *path;  // checked above
  std::cout << states.size() - 1 << " crossings\n";
  for (std::size_t i = 1; i < states.size(); ++i) {
    const auto& [m_before, c_before, boat_before] = states[i - 1];
    const auto& [m, c, boat_left] = states[i];
    // The load is the change in the left bank, so it need not be stored.
    std::cout << std::setw(4) << i << ". " << std::abs(m_before - m) << "M "
              << std::abs(c_before - c) << "C " << (boat_left ? "<-" : "->")
              << " left " << m << "M " << c << "C\n";
  }
}

int main() {
  PrintSolution({3, 3, 2});
  PrintSolution({4, 4, 2});
}
```

Terminal output:

```text
3M 3C, boat 2: 11 crossings
   1. 0M 2C -> left 3M 1C
   2. 0M 1C <- left 3M 2C
   3. 0M 2C -> left 3M 0C
   4. 0M 1C <- left 3M 1C
   5. 2M 0C -> left 1M 1C
   6. 1M 1C <- left 2M 2C
   7. 2M 0C -> left 0M 2C
   8. 0M 1C <- left 0M 3C
   9. 0M 2C -> left 0M 1C
  10. 0M 1C <- left 0M 2C
  11. 0M 2C -> left 0M 0C
4M 4C, boat 2: no solution
```

The arrow is the boat's direction: `->` toward the right bank and `<-` back.
The last crossing leaves the left bank empty. The steps match the animation
above and the path that [`examples.cpp`](examples.cpp) prints.

</details>

---

### 2. When actions have different costs

Four people must cross a narrow bridge at night. At most two cross at once,
someone must carry the single torch on every crossing, and a pair walks at the
slower person's pace. With crossing times `A = 1`, `B = 2`, `C = 5`, and
`D = 10` minutes, what is the least total time?

Every solution needs at least five crossings: three trips toward the far side
and two returns with the torch. BFS minimizes the *number* of crossings, so it
would accept any five-crossing plan. But two five-crossing plans can cost
different amounts:

| Plan | Crossings | Total |
|------|-----------|-------|
| `A` escorts everyone | `AD` 10, `A` 1, `AC` 5, `A` 1, `AB` 2 | 19 |
| the two slow people cross together | `AB` 2, `A` 1, `CD` 10, `B` 2, `AB` 2 | 17 |

The objective is total time, which is a sum of edge weights. Week 14 already
warned that BFS assumes unit edges; this puzzle is the concrete counterexample.

#### Try it now [Core live] — compare two plans (4 minutes)

For the times `1, 2, 5, 10`, verify both totals above. Then answer: which plan
would BFS return, and why can't the answer be "the one with fewer crossings"?

<details>
<summary>Reveal solution</summary>

Arithmetic trace: `10 + 1 + 5 + 1 + 2 = 19` and `2 + 1 + 10 + 2 + 2 = 17`.
Both plans use five crossings, so BFS sees them as equally short and returns
whichever its successor order discovers first. The search policy must compare
accumulated *time*, not crossing count. This is a design explanation; no
program output.

</details>

---

### 3. Dijkstra's algorithm

Dijkstra's algorithm replaces the FIFO queue with a **priority queue** ordered
by the best known cost from the start. With nonnegative edge costs it keeps
this invariant:

```text
when a state is popped with its current best cost,
no cheaper route to that state can be found later
```

Popping the cheapest state first makes this true: any other route must leave
the set of finished states through some queued state that already costs at
least as much, and nonnegative edges can only add to that cost.

`std::priority_queue` is a max-heap by default. Passing `std::greater` makes
`top()` the smallest pair, and pairs compare by their first member:

```cpp
#include <algorithm>
#include <cstddef>
#include <functional>
#include <iostream>
#include <limits>
#include <queue>
#include <stdexcept>
#include <utility>
#include <vector>

// Bit i of `far` is 1 when person i has crossed; `torch_far` records the torch.
struct TorchState {
  unsigned far;
  bool torch_far;
};

std::size_t Encode(TorchState state, std::size_t people) {
  return state.far | (static_cast<std::size_t>(state.torch_far) << people);
}

TorchState Decode(std::size_t key, std::size_t people) {
  return {static_cast<unsigned>(key & ((std::size_t{1} << people) - 1)),
          ((key >> people) & 1U) != 0};
}

// Number of keys Encode can produce: n person bits plus one torch bit.
std::size_t KeyCount(std::size_t people) {
  return std::size_t{1} << (people + 1);
}

struct Crossing {
  TorchState next;
  int minutes;
};

// One or two people on the torch side cross together at the slower pace.
std::vector<Crossing> TorchSuccessors(TorchState state,
                                      const std::vector<int>& minutes) {
  std::vector<Crossing> result;
  const auto on_torch_side = [&](std::size_t person) {
    return (((state.far >> person) & 1U) != 0) == state.torch_far;
  };
  for (std::size_t i = 0; i < minutes.size(); ++i) {
    if (!on_torch_side(i)) continue;
    for (std::size_t j = i; j < minutes.size(); ++j) {  // j == i: alone
      if (!on_torch_side(j)) continue;
      const unsigned movers = (1U << i) | (1U << j);
      result.push_back({{state.far ^ movers, !state.torch_far},
                        std::max(minutes[i], minutes[j])});
    }
  }
  return result;
}

int MinCrossingTime(const std::vector<int>& minutes) {
  const std::size_t people = minutes.size();
  if (people == 0 || people > 16) {
    throw std::invalid_argument{"between 1 and 16 people are supported"};
  }
  for (const int value : minutes) {
    if (value <= 0) {
      throw std::invalid_argument{"crossing times must be positive"};
    }
  }
  constexpr int kInfinity = std::numeric_limits<int>::max();
  std::vector<int> best(KeyCount(people), kInfinity);  // every key unreached
  // Not read here: the lab Extension follows it from the goal to print the
  // schedule, as SolveTorch in examples.cpp does.
  std::vector<std::size_t> parent(best.size());
  const std::size_t start = Encode({0U, false}, people);
  const std::size_t goal =
      Encode({static_cast<unsigned>((1U << people) - 1), true}, people);

  using Entry = std::pair<int, std::size_t>;  // (elapsed minutes, state key)
  std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> frontier;

  best[start] = 0;
  parent[start] = start;
  frontier.push({0, start});
  while (!frontier.empty()) {
    const auto [elapsed, key] = frontier.top();
    frontier.pop();
    if (elapsed != best[key]) continue;  // stale entry
    if (key == goal) break;              // goal is final
    for (const Crossing& crossing :
         TorchSuccessors(Decode(key, people), minutes)) {
      const std::size_t next = Encode(crossing.next, people);
      const int candidate = elapsed + crossing.minutes;
      if (candidate < best[next]) {
        best[next] = candidate;  // relax: improve, but do not finalize
        parent[next] = key;
        frontier.push({candidate, next});
      }
    }
  }
  return best[goal];
}

int main() {
  std::cout << "1 2 5 10 -> " << MinCrossingTime({1, 2, 5, 10}) << '\n';
  std::cout << "2 4 5 10 -> " << MinCrossingTime({2, 4, 5, 10}) << '\n';
}
```

Output:

```text
1 2 5 10 -> 17
2 4 5 10 -> 23
```

The first instance matches the better plan in the previous table; the second is
the notebook's instance, which Section 4 returns to.

The guard runs before the search. Without it, an empty list would return
`kInfinity`, because its goal key differs from the start key and no move
reaches it. A large
list would make the shifts and the `2^(n+1)` table unusable. A zero or negative
time would break the nonnegative-cost assumption.

Compare this with Week 14:

| | BFS (Week 14) | Dijkstra (Week 15) |
|---|---|---|
| worklist | `std::queue`, FIFO | `std::priority_queue`, cheapest first |
| edge costs | all equal | any nonnegative values |
| when a state is recorded | marked at discovery | relaxed at discovery, may improve |
| when a state is final | at discovery | when popped with its best cost |
| duplicate queue entries | prevented | allowed; stale ones are skipped |

`std::priority_queue` cannot lower the priority of an entry already inside it.
Pushing a second, cheaper entry and skipping the old one when it surfaces is
called **lazy deletion**. The comparison `elapsed != best[key]` is how the loop
recognizes the old entry.

The 2025 notebook stored costs as negative numbers so the default max-heap
behaved like a min-heap. That works, but `std::greater` states the intent
directly and avoids negating every cost twice.

#### Try it now [Core live] — trace the priority queue (6 minutes)

Trace Dijkstra from `S` on this directed graph, whose edge labels are costs:

```mermaid
flowchart LR
    S((S)) -->|1| A((A))
    S -->|4| B((B))
    A -->|2| B
    A -->|6| C((C))
    B -->|3| C
```

The edges are `S→A 1`, `S→B 4`, `A→B 2`, `A→C 6`, and `B→C 3`. List the queue
after each pop, mark the stale entry, and give the final cost and path to `C`.

<details>
<summary>Reveal solution</summary>

Trace of `(cost, state)` pairs, cheapest first (not program output):

```text
pop (0,S)  push (1,A) (4,B)          queue: (1,A) (4,B)
pop (1,A)  push (3,B) (7,C)          queue: (3,B) (4,B) (7,C)
pop (3,B)  push (6,C)                queue: (4,B) (6,C) (7,C)
pop (4,B)  stale: best[B] is 3       queue: (6,C) (7,C)
pop (6,C)  goal is final
```

The cost is `6` along `S→A→B→C`. The direct edge to `B` was discovered first,
but a cheaper route replaced it before `B` was popped. That is why Dijkstra
cannot mark states final at discovery as BFS does.

</details>

### Auditing generated Dijkstra code

AI-generated weighted-search code often compiles and passes a test whose
cheapest route is also the shortest one, while it:

- marks a state final when it is pushed, which is correct only for BFS;
- declares `std::priority_queue<Entry>` without `std::greater`, so the most
  expensive entry is popped first;
- uses a FIFO `std::queue` and calls the result Dijkstra;
- negates costs for a max-heap and forgets to negate one of them back;
- accepts a negative edge cost instead of rejecting it; or
- omits the stale-entry check, which is still correct but repeats work.

Audit such code with a graph like the one in the previous trace, where the
first route discovered is not the cheapest. A test in which BFS and Dijkstra
agree cannot detect any of these defects.

#### Try it now [Core live] — audit generated Dijkstra code (3 minutes)

A generated solver for the previous graph has one of these changes. For each,
does it still return cost `6` for `C`?

1. The line `if (elapsed != best[key]) continue;` is deleted.
2. Each state is marked final, and never relaxed again, when it is first pushed.
3. The queue is declared as `std::priority_queue<Entry> frontier;`.

<details>
<summary>Reveal solution</summary>

Results from running each variant on the trace graph:

| Change | Cost for `C` | Why |
|--------|--------------|-----|
| no stale check | `6` | the stale `(4,B)` is expanded again, but `4 + 3` cannot beat `6` |
| final at push | `7` | `B` is fixed at `4` and `C` at `7` through `A` before the cheaper route through `B` is seen |
| default max-heap | `7` | `(4,B)` is popped before `(1,A)` and pushes `(7,C)`, which is then popped before `(1,A)` and treated as final |

Only the first change is safe. Variants 2 and 3 fail exactly on a graph where
the first discovered route is not the cheapest, which is why that graph belongs
in the test suite. This is a review exercise; the costs come from running each
variant.

</details>

---

### 4. Encoding the torch state

One person is either near or far, so the people on the far side form a set of
`n` bits. One more bit records where the torch is:

```cpp
#include <cstddef>
#include <iostream>

// Bit i of `far` is 1 when person i has crossed; `torch_far` records the torch.
struct TorchState {
  unsigned far;
  bool torch_far;
};

std::size_t Encode(TorchState state, std::size_t people) {
  return state.far | (static_cast<std::size_t>(state.torch_far) << people);
}

TorchState Decode(std::size_t key, std::size_t people) {
  return {static_cast<unsigned>(key & ((std::size_t{1} << people) - 1)),
          ((key >> people) & 1U) != 0};
}

// Number of keys Encode can produce: n person bits plus one torch bit.
std::size_t KeyCount(std::size_t people) {
  return std::size_t{1} << (people + 1);
}

int main() {
  const std::size_t people = 4;  // A, B, C, D are bits 0..3
  std::cout << "start key = " << Encode({0b0000U, false}, people) << '\n';
  std::cout << "A and B crossed = " << Encode({0b0011U, true}, people) << '\n';
  std::cout << "goal key = " << Encode({0b1111U, true}, people) << '\n';
  const TorchState decoded = Decode(19, people);
  std::cout << "key 19: far = " << decoded.far
            << ", torch far = " << decoded.torch_far << '\n';
  std::cout << "keys reserved = " << KeyCount(people) << '\n';
}
```

Output:

```text
start key = 0
A and B crossed = 19
goal key = 31
key 19: far = 3, torch far = 1
keys reserved = 32
```

After `A` and `B` cross, bits 0 and 1 are set (`3`) and the torch bit adds
`16`, giving key `19`.

The key fits in `n + 1` bits, so `best` and `parent` can be vectors of
`KeyCount(n) = 2^(n+1)` entries instead of maps. `KeyCount` sits beside
`Encode` because the table size depends on the encoding: a change to one must
change the other. Every entry of `best` starts at `kInfinity`, the usual
Dijkstra "not reached yet", so one comparison `candidate < best[next]` both
discovers and improves a state. Successors choose one or two people on the torch
side and flip their bits with `^`. The notebook stored two `vector<int>` banks
and a direction; the bitmask keeps the same information with one source of
truth, which is the same reason `RiverState` stores only the left bank.

[`examples.cpp`](examples.cpp) also records parents and prints the optimal
schedule:

```text
torch total = 17
  0: ABCD* | 
  2: CD | AB*
  3: ACD* | B
  13: A | BCD*
  15: AB* | CD
  17:  | ABCD*
```

The `*` marks the bank that holds the torch. For the notebook's times
`2, 4, 5, 10` the same code prints `torch total = 23`, this time with the
escort plan.

![Animated 17-minute bridge-and-torch plan for crossing times 1, 2, 5, and 10: A and B cross (2), A returns (3), C and D cross (13), B returns (15), A and B cross (17)](figures/bridge_torch.svg)

The animation follows the same schedule. Each crossing lasts as long as its
slower walker, so the clock advances 10 minutes while `C` and `D` cross
together.

#### Try it now [Core live] — size the state space (2 minutes)

How many keys does the encoding reserve for four people, and for sixteen? Are
all of them reachable?

<details>
<summary>Reveal solution</summary>

Four people need `2^(4+1) = 32` keys and sixteen need `2^17 = 131,072`. Not all
keys are reachable: the start has everyone and the torch on the near side, and
each crossing moves the torch with its walkers, so some combinations never
appear. Reserving them keeps indexing simple. This is a size estimate; no
program output.

</details>

---

### Hour 1 weighted-search lab

Complete the two Hour 1 functions in the starter:

1. `ShortestCost` runs Dijkstra on an explicit graph. Its driver uses the trace
   graph above, so the expected cost `6` matches your hand trace. It returns no
   value for an unreachable goal and rejects invalid vertices and negative
   costs.
2. `MinCrossingTime` runs Dijkstra on the torch state graph. Its driver tests
   one person, two people, the classic `1, 2, 5, 10` instance, the notebook's
   `2, 4, 5, 10` instance, empty input, and an invalid time.

Extension: the starter returns only the total time. Add a `parent` vector, as
`SolveTorch` in [`examples.cpp`](examples.cpp) does, print the reconstructed
schedule, and check every step by hand.

#### Try it now [Extension] — derive the two strategies (8 minutes)

Sort the four times as `t1 <= t2 <= t3 <= t4`. Write a formula for the escort
plan and for the "slow pair together" plan, and evaluate both for `1, 2, 5, 10`
and `2, 4, 5, 10`.

<details>
<summary>Reveal solution</summary>

Escort: `t4 + t1 + t3 + t1 + t2 = 2·t1 + t2 + t3 + t4`. Slow pair together:
`t2 + t1 + t4 + t2 + t2 = t1 + 3·t2 + t4`.

| Times | Escort | Slow pair | Minimum |
|-------|--------|-----------|---------|
| `1, 2, 5, 10` | 19 | 17 | 17 |
| `2, 4, 5, 10` | 23 | 24 | 23 |

Neither formula always wins, which is why a search is the safer first program.
A formula is valuable as a property check against Dijkstra on small inputs.
This is derived arithmetic; the program prints only the minimum.

</details>

---

## Hour 2 — Expressive C++17

> **Hour 2 route:** [Structured bindings](#5-structured-bindings-name-the-parts)
> → [`if` with an initializer](#6-if-with-an-initializer)
> → [Variant visitors](#7-variant-and-the-overloaded-visitor)
> → [Fold expressions](#8-variadic-templates-and-fold-expressions)
> → [Reductions](#9-accumulate-reduce-and-transform_reduce)
> → [checkpoint](#hour-2-checkpoint)

> **Core implementation:** rewrite an event handler as a `std::variant` with an
> overloaded visitor, and implement one fold expression.

Several of these features have already appeared without a full explanation:
Week 14 unpacked queue entries with `auto [row, column]`, and the Week 13
appendix used `std::visit`. This hour states their rules.

### 5. Structured bindings name the parts

A structured binding gives names to the elements of an array, the members of a
simple struct, or the parts of a `pair` or `tuple`:

```cpp
#include <iostream>
#include <stdexcept>

struct Division {
  int quotient;
  int remainder;
};

Division Divide(int dividend, int divisor) {
  if (divisor == 0) throw std::invalid_argument{"division by zero"};
  return {dividend / divisor, dividend % divisor};
}

int main() {
  const auto [quotient, remainder] = Divide(14, 3);  // 4 and 2
  std::cout << "14 / 3 = " << quotient << " r " << remainder << '\n';
}
```

Output:

```text
14 / 3 = 4 r 2
```

The declaration first creates one hidden object and then names its parts. The
qualifiers before the brackets apply to that hidden object:

- `auto [a, b] = x;` copies `x`, so `a` and `b` name parts of the copy;
- `auto& [a, b] = x;` binds to `x` itself; and
- `const auto& [a, b] = x;` binds without copying and forbids modification.

This explains a warning that GCC gives with `-Wall` for a loop such as
`for (const auto [row, column] : starts)` over a vector of pairs:
`loop variable '<structured bindings>' creates a copy`. Each iteration copies a
pair; `const auto& [row, column]` names the stored pair directly.

Map elements are `pair<const Key, Value>`, so a binding to a map element can
modify the value but never the key:

```cpp
#include <iostream>
#include <map>
#include <string>

int main() {
  std::map<std::string, int> scores{{"Alice", 95}, {"Bob", 80}};
  for (auto& [name, score] : scores) {
    score += 1;  // changes the map
    // name += "!";  // error: name refers to a const key
  }
  for (const auto& [name, score] : scores) {
    std::cout << name << ' ' << score << '\n';
  }
}
```

Output:

```text
Alice 96
Bob 81
```

#### Try it now [Core live] — copy or reference? (4 minutes)

Predict the output:

```cpp
#include <iostream>

int main() {
  int values[2] = {1, 2};
  auto [x, y] = values;
  auto& [rx, ry] = values;
  x = 10;
  rx = 20;
  std::cout << values[0] << ' ' << values[1] << ' ' << x << ' ' << y << '\n';
  (void)ry;
}
```

<details>
<summary>Reveal solution</summary>

Terminal output:

```text
20 2 10 2
```

`auto [x, y]` copied the whole array, so assigning `x` changed only the copy.
`auto& [rx, ry]` refers to `values`, so assigning `rx` changed `values[0]`.
`y` was copied before either assignment and is still `2`.

</details>

---

### 6. `if` with an initializer

C++17 lets an `if` or `switch` declare a variable whose scope is the statement:

```cpp
#include <iostream>
#include <map>
#include <string>

int main() {
  const std::map<std::string, int> scores{{"Alice", 96}, {"Bob", 81}};
  if (const auto found = scores.find("Bob"); found != scores.end()) {
    std::cout << found->first << " now has " << found->second << '\n';
  }
}
```

Output:

```text
Bob now has 81
```

The iterator exists only while it is meaningful. Before C++17 the same effect
required an extra block or left a name such as `it` visible to later code,
where a second lookup could accidentally reuse it. The notebook compared
exactly these three forms.

#### Try it now [Core live] — find the scope error (3 minutes)

Which line fails to compile, and why does the `else` branch compile?

```cpp
#include <iostream>
#include <map>
#include <string>

int main() {
  const std::map<std::string, int> scores{{"Alice", 96}, {"Bob", 81}};
  if (const auto found = scores.find("Eve"); found != scores.end()) {
    std::cout << found->second << '\n';
  } else {
    std::cout << "missing: " << (found == scores.end()) << '\n';
  }
  std::cout << found->second << '\n';
}
```

<details>
<summary>Reveal solution</summary>

The last line is a compiler error such as `'found' was not declared in this
scope`. A variable declared in the initializer is visible in the condition, in
the `then` branch, and in the `else` branch, then ends with the whole `if`
statement. Without the last line the program prints `missing: 1` because `Eve`
is absent.

</details>

---

### 7. Variant and the overloaded visitor

Week 13 used virtual functions when the set of types is open. When a game
event is exactly one of a few known kinds, a `std::variant` stores it by value:

```cpp
#include <iostream>
#include <variant>

struct KeyPress {
  char key;
};
struct MouseClick {
  int x;
  int y;
};
struct Tick {
  double seconds;
};
using Event = std::variant<KeyPress, MouseClick, Tick>;

int main() {
  Event event = KeyPress{'w'};  // stores a KeyPress by value
  std::cout << event.index() << ' ' << std::get<KeyPress>(event).key << '\n';
  event = MouseClick{3, 4};  // replaces it with a MouseClick
  std::cout << event.index() << ' ' << std::holds_alternative<MouseClick>(event)
            << '\n';
  if (const auto* click = std::get_if<MouseClick>(&event)) {
    std::cout << click->x + click->y << '\n';
  }
}
```

Output:

```text
0 w
1 1
7
```

`index()` reports which alternative is active, `std::get<T>` reads it, and
`std::get_if<T>` returns a null pointer instead of throwing when another
alternative is active. Assigning a different alternative destroys the old one.

`std::visit` calls a visitor with whichever alternative is active. The
notebook's `overloaded` helper merges several lambdas into one visitor:

```cpp
#include <iostream>
#include <string>
#include <variant>
#include <vector>

struct KeyPress {
  char key;
};
struct MouseClick {
  int x;
  int y;
};
struct Tick {
  double seconds;
};
using Event = std::variant<KeyPress, MouseClick, Tick>;

template <class... Ts>
struct Overloaded : Ts... {
  using Ts::operator()...;
};
template <class... Ts>
Overloaded(Ts...) -> Overloaded<Ts...>;

std::string Describe(const Event& event) {
  return std::visit(
      Overloaded{
          [](const KeyPress& press) { return std::string{"key "} + press.key; },
          [](const MouseClick& click) {
            return "click (" + std::to_string(click.x) + "," +
                   std::to_string(click.y) + ")";
          },
          [](const Tick& tick) {
            return "tick " +
                   std::to_string(static_cast<int>(tick.seconds * 1000)) +
                   " ms";
          }},
      event);
}

int main() {
  const std::vector<Event> events{MouseClick{0, 7}, KeyPress{'q'}};
  for (const Event& event : events) {
    std::cout << Describe(event) << '\n';
  }
}
```

Output:

```text
click (0,7)
key q
```

Read the helper one line at a time:

1. `struct Overloaded : Ts...` inherits from every lambda's closure type.
2. `using Ts::operator()...;` brings all of their call operators into one
   overload set, so ordinary overload resolution picks the matching lambda.
3. The deduction guide lets `Overloaded{lambda1, lambda2, lambda3}` deduce
   `Ts` from the arguments. C++17 needs this line; C++20 deduces it alone.

Without line 2, name lookup finds an `operator()` in several base classes and
stops with `request for member 'operator()' is ambiguous` before overload
resolution starts. Without the guide, C++17 reports
`class template argument deduction failed`: `Overloaded` is an aggregate with
no constructor to deduce from.

A lambda is an object of an unnamed class with one `operator()`, so the helper
only assembles a class you could write by hand. This visitor is equivalent to
the `Overloaded` call in `Describe`:

```cpp
#include <iostream>
#include <string>
#include <variant>
#include <vector>

struct KeyPress {
  char key;
};
struct MouseClick {
  int x;
  int y;
};
struct Tick {
  double seconds;
};
using Event = std::variant<KeyPress, MouseClick, Tick>;

// What Overloaded{...} generates: one class, one call operator per type.
struct DescribeVisitor {
  std::string operator()(const KeyPress& press) const {
    return std::string{"key "} + press.key;
  }
  std::string operator()(const MouseClick& click) const {
    return "click (" + std::to_string(click.x) + "," + std::to_string(click.y) +
           ")";
  }
  std::string operator()(const Tick& tick) const {
    return "tick " + std::to_string(static_cast<int>(tick.seconds * 1000)) +
           " ms";
  }
};

int main() {
  const std::vector<Event> events{Tick{0.5}, KeyPress{'x'}};
  for (const Event& event : events) {
    std::cout << std::visit(DescribeVisitor{}, event) << '\n';
  }
}
```

Output:

```text
tick 500 ms
key x
```

The hand-written class is easier to read the first time and can be reused by
name. `Overloaded` keeps each case next to the call that uses it, which suits a
visitor needed in only one place. Both give the same completeness check.

Every visitor must accept every alternative. That gives the compile-time
completeness check described in the Week 13 appendix: adding a fourth event
type breaks each visitor that ignores it.

#### Try it now [Core live] — add an event (5 minutes)

Predict the output of `Describe` for `KeyPress{'w'}`, `MouseClick{3, 4}`, and
`Tick{0.016}`. Then add `struct Quit {};` to `Event` without changing
`Describe`. What does the compiler report?

<details>
<summary>Reveal solution</summary>

Terminal output for the three events:

```text
key w
click (3,4)
tick 16 ms
```

After adding `Quit`, the program no longer compiles. The diagnostic comes from
inside the `<variant>` header; GCC 13 begins with
`no type named 'type' in 'struct std::invoke_result<Overloaded<...>, const Quit&>'`,
meaning that the visitor cannot be called with a `Quit`. Wording varies by
compiler, so look for the alternative's name. Add a
`[](const Quit&) { return std::string{"quit"}; }` lambda to fix it. A
virtual hierarchy would instead accept the new class silently and rely on its
own overrides.

</details>

---

### 8. Variadic templates and fold expressions

A template parameter pack `class... Args` accepts any number of arguments. A
**fold expression** applies one binary operator across the whole pack:

```cpp
#include <iostream>
#include <utility>
#include <vector>

template <class... Args>
bool AllOf(Args... args) {
  return (... && args);  // ((a1 && a2) && a3) ...
}

template <class... Args>
auto Sum(Args... args) {
  return (0 + ... + args);  // (((0 + a1) + a2) + a3) ...
}

template <class T, class... Args>
void PushBackAll(std::vector<T>& values, Args&&... args) {
  (values.push_back(std::forward<Args>(args)), ...);
}

int main() {
  std::vector<int> values;
  PushBackAll(values, 6, 7, 42, 13);
  for (const int value : values) {
    std::cout << value << ' ';
  }
  std::cout << '\n'
            << std::boolalpha << AllOf(true, false) << ' ' << Sum(1, 2, 3)
            << ' ' << Sum(1, 2.5) << '\n';
}
```

Output:

```text
6 7 42 13 
false 6 3.5
```

`Sum(1, 2.5)` is `3.5` because `0 + 1` is an `int` and adding `2.5` promotes
the result to `double`, exactly as two ordinary `+` expressions would.

| Form | Name | Expansion |
|------|------|-----------|
| `(... op pack)` | unary left fold | `((p1 op p2) op ...) op pn` |
| `(pack op ...)` | unary right fold | `p1 op (... op (pn-1 op pn))` |
| `(init op ... op pack)` | binary left fold | `((init op p1) op ...) op pn` |
| `(pack op ... op init)` | binary right fold | `p1 op (... op (pn op init))` |

An empty pack is allowed in a unary fold only for `&&` (gives `true`), `||`
(gives `false`), and the comma operator (gives `void()`). For `+` the binary
form supplies the identity, which is why `Sum` starts from `0`. The comma fold
in `PushBackAll` evaluates its operands left to right, so the elements keep
argument order.

#### Try it now [Core live] — predict the folds (4 minutes)

Predict `AllOf(3 > 2, 2 > 1, 5 > 4)`, `AllOf()`, `Sum(1, 2, 3, 4, 5, 6, 7)`,
and `Sum()`. What happens if `Sum` were written as `return (... + args);` and
called with no arguments?

<details>
<summary>Reveal solution</summary>

With `std::boolalpha` the terminal output is:

```text
true true 28 0
```

`AllOf()` is `true` because `&&` has a defined empty value. `(... + args)` with
an empty pack is a compiler error (`fold of empty expansion over operator+`),
because there is no single correct "empty sum" for every type: `0` for `int`,
`""` for `std::string`. The binary form makes the caller's choice explicit.

</details>

---

### 9. `accumulate`, `reduce`, and `transform_reduce`

Week 11 introduced `std::accumulate`, which folds a range strictly from left to
right. C++17 adds two algorithms that may regroup and reorder operations, for
example to run in parallel:

```cpp
#include <functional>
#include <iostream>
#include <numeric>
#include <vector>

int main() {
  const std::vector<double> x{1.0, 2.0, 3.0};
  const std::vector<double> y{4.0, 5.0, 6.0};

  std::cout << std::transform_reduce(x.begin(), x.end(), y.begin(), 0.0)
            << '\n';  // 32: dot product
  std::cout << std::transform_reduce(x.begin(), x.end(), 0.0, std::plus<>{},
                                     [](double v) { return v * v; })
            << '\n';  // 14: sum of squares
  std::cout << std::reduce(x.begin(), x.end(), 0.0) << '\n';  // 6
}
```

Output:

```text
32
14
6
```

| Algorithm | Order | Requirement on the operation |
|-----------|-------|------------------------------|
| `accumulate` | strictly left to right | any operation |
| `reduce` | unspecified grouping and order | associative and commutative |
| `transform_reduce` | transform each element, then `reduce` | same as `reduce` |

Floating-point addition is only approximately associative, so a parallel
`reduce` may differ from `accumulate` in the last digits.

The notebook also used `accumulate` to build vectors, for instance reversing a
list by pushing into an accumulator. Before C++20, `accumulate` copies the
accumulator on every step, so that idiom costs O(n²). The direct tools are
clearer and linear: `std::reverse_copy` for reversal, `std::equal` against
reverse iterators for a palindrome test, and a loop or `std::unique` for
compression.

#### Try it now [Core live] — choose the reduction (3 minutes)

For `v = {1, 2, 3}`, what does `std::accumulate(v.begin(), v.end(), 0,
std::minus<>{})` return? Is `std::reduce(v.begin(), v.end(), 0,
std::minus<>{})` a valid replacement?

<details>
<summary>Reveal solution</summary>

`accumulate` computes `((0 - 1) - 2) - 3 = -6`. `reduce` is not a valid
replacement: subtraction is neither associative nor commutative, so the result
is unspecified and may change between library implementations or execution
policies. Use `reduce` only for operations such as `+`, `*`, `min`, and `max`
on exact types. This is a design explanation; the first call prints `-6`.

</details>

---

### Hour 2 checkpoint

Rewrite one event or message handler from the final project as a
`std::variant` visited by `Overloaded`, iterate a map with
`const auto& [key, value]`, and replace one hand-written sum with the
appropriate algorithm. Keep each behavior covered by a test.

#### Try it now [Extension] — run-length encoding (6 minutes)

The notebook compressed `aaaabbbbbcccc` into `(4,a) (5,b) (4,c)` with
`accumulate`. Write a linear version that returns
`std::vector<std::pair<char, int>>`, then print it with a structured binding.

<details>
<summary>Reveal solution</summary>

```cpp
#include <iostream>
#include <string>
#include <utility>
#include <vector>

std::vector<std::pair<char, int>> RunLengthEncode(const std::string& text) {
  std::vector<std::pair<char, int>> runs;
  for (const char symbol : text) {
    if (!runs.empty() && runs.back().first == symbol) {
      ++runs.back().second;
    } else {
      runs.push_back({symbol, 1});
    }
  }
  return runs;
}

int main() {
  for (const auto& [symbol, count] : RunLengthEncode("aaaabbbbbcccc")) {
    std::cout << '(' << count << ',' << symbol << ") ";
  }
  std::cout << '\n' << RunLengthEncode("").size() << '\n';
}
```

Terminal output:

```text
(4,a) (5,b) (4,c) 
0
```

The `runs.empty()` test makes the empty string return no runs instead of
reading `back()` of an empty vector, which the notebook's `x[0]` initializer
did not guard against.

</details>

---

## Hour 3 — C++ beyond C++17 and beyond one process

> **Hour 3 route:** [Ranges](#10-c20-ranges-lazy-pipelines)
> → [Concepts](#11-c20-concepts-named-requirements)
> → [`std::format`](#12-c20-stdformat)
> → [Calling C++ from Python](#13-calling-c-from-python)
> → [Parallel loops](#14-parallel-loops-and-the-gpu)
> → [studio](#hour-3-reading-studio)

> **Core implementation:** read and modify the C++20 example program. The
> course baseline stays C++17; compile this hour's programs with `-std=c++20`.
> Python bindings, OpenMP, and CUDA are demonstrations, not project
> requirements.

### 10. C++20 ranges: lazy pipelines

A **view** is a lightweight range that computes its elements on demand. The `|`
operator composes views into a pipeline:

```cpp
#include <algorithm>
#include <iostream>
#include <ranges>
#include <vector>

constexpr bool IsPrime(int value) {
  if (value < 2) return false;
  for (int divisor = 2; divisor <= value / divisor; ++divisor) {
    if (value % divisor == 0) return false;
  }
  return true;
}

int main() {
  for (const int prime : std::views::iota(1'000'000) |
                             std::views::filter(IsPrime) |
                             std::views::take(5)) {
    std::cout << ' ' << prime;
  }
  std::cout << '\n';

  std::vector<int> scores{70, 95, 88, 92};
  std::ranges::sort(scores);  // no begin/end pair needed
  std::cout << scores.front() << ".." << scores.back() << '\n';
}
```

Output:

```text
 1000003 1000033 1000037 1000039 1000081
70..95
```

`iota(1'000'000)` is unbounded. The loop still ends because `take(5)` stops
asking for elements, and `filter` tests numbers only when asked. Nothing is
stored in an intermediate vector.

Pipelines can be named before they have a source:

```cpp
#include <iostream>
#include <ranges>
#include <vector>

constexpr bool IsPrime(int value) {
  if (value < 2) return false;
  for (int divisor = 2; divisor <= value / divisor; ++divisor) {
    if (value % divisor == 0) return false;
  }
  return true;
}

int main() {
  const auto twice_square_minus_one =
      std::views::transform([](int n) { return 2 * n * n - 1; }) |
      std::views::filter(IsPrime);
  for (const int value : std::vector<int>{17, 5, 41} | twice_square_minus_one) {
    std::cout << value << ' ';
  }
  std::cout << '\n';
}
```

The output is the subject of the next **Try it now**. Range algorithms also
accept a whole container: `std::ranges::sort(scores)`, used in the previous
program, replaces `std::sort(scores.begin(), scores.end())`.

A view usually **refers** to its source; it does not own it. The Week 11
invalidation rules and the Week 12 lifetime rules therefore still apply: a view
over a vector that has been destroyed is dangling, and a view over a vector
that reallocates may read invalid elements. Piping a temporary container, as
in `std::vector<int>{17, 5, 41} | twice_square_minus_one`, is the exception:
C++20 moves the temporary into an `owning_view`, so that loop is safe.

#### Try it now [Core live] — predict the pipeline (4 minutes)

Predict the output of the `{17, 5, 41} | twice_square_minus_one` loop. Which
value is computed but rejected, and why?

<details>
<summary>Reveal solution</summary>

Terminal output:

```text
577 3361 
```

The transform produces `577`, `49`, and `3361`. `49 = 7 × 7` is not prime, so
`filter` drops it. Nothing runs until the loop asks for the next element, and
`transform` stores no results. A kept value is therefore computed twice: once
when `filter` tests it and again when the loop reads it. Logging the lambda
shows `17` and `41` twice and `5` once. Keep a transform cheap and free of side
effects, or materialize its results first.

</details>

---

### 11. C++20 concepts: named requirements

A Week 11 template accepted any type and failed deep inside its body when an
operation was missing. A **concept** states the requirement in the signature:

```cpp
#include <concepts>
#include <iostream>
#include <string>
#include <vector>

template <class T>
concept Addable = requires(const T& a, const T& b) {
  { a + b } -> std::convertible_to<T>;
};

template <Addable T>
T SumAll(const std::vector<T>& values, T initial) {
  for (const T& value : values) {
    initial = initial + value;
  }
  return initial;
}

int main() {
  std::cout << SumAll<int>({1, 2, 3}, 0) << ' '
            << SumAll<std::string>({"con", "cept"}, "") << '\n';
}
```

Output:

```text
6 concept
```

A `requires` expression lists expressions that must compile, optionally with a
constraint on their result type. Concepts can be tested directly:

```cpp
#include <concepts>
#include <iostream>
#include <string>

template <class T>
concept Addable = requires(const T& a, const T& b) {
  { a + b } -> std::convertible_to<T>;
};

struct Money {
  long long cents;
  Money operator+(const Money& other) const {
    return {cents + other.cents};
  }
};

struct Point {
  int x;
  int y;
};  // no operator+

static_assert(Addable<int>);
static_assert(Addable<std::string>);
static_assert(!Addable<Point>);  // Point has no operator+

int main() {
  std::cout << std::boolalpha << Addable<double> << '\n';
}
```

Output:

```text
true
```

The program prints `Addable<double>`; the three `static_assert` lines produce no
output because they hold.

Calling `SumAll<Point>` now fails at the call with a diagnostic such as
`constraints not satisfied` and a note that `a + b` is invalid, rather than with
an error inside the loop body. Concepts document the template contract in the
same way the Week 9 constructor documented a class invariant.

#### Try it now [Core live] — evaluate the concept (4 minutes)

Which of these are `true`: `Addable<int>`, `Addable<std::string>`,
`Addable<Money>` (with `Money operator+(const Money&) const`),
`Addable<Point>`, and `Addable<const char*>`?

<details>
<summary>Reveal solution</summary>

`int`, `std::string`, and `Money` satisfy the concept. `Point` has no `+`.
`const char*` does not: adding two pointers is ill-formed, even though adding a
pointer and an integer is allowed. These are compile-time facts; a
`static_assert` on a false one is a compiler error, and a true one produces no
output.

</details>

---

### 12. C++20 `std::format`

`std::format` builds a string from a format string with `{}` placeholders. The
format string is checked against the argument types at compile time, unlike
`printf`:

```cpp
#include <format>
#include <iostream>

int main() {
  std::cout << std::format("{:>6.2f}|", 3.14159) << '\n';  // "  3.14|"
  std::cout << std::format("{} + {} = {}", 2, 3, 2 + 3) << '\n';
}
```

Output:

```text
  3.14|
2 + 3 = 5
```

A user-defined type becomes formattable by specializing `std::formatter`. The
`parse` member reads the text after `:` inside the braces, and `format`
writes the value:

```cpp
#include <format>
#include <iostream>

struct Point {
  int x;
  int y;
};

template <>
struct std::formatter<Point> {
  bool json = false;

  constexpr auto parse(std::format_parse_context& context) {
    auto it = context.begin();
    if (it != context.end() && *it == 'j') {
      json = true;
      ++it;
    }
    if (it != context.end() && *it != '}') {
      throw std::format_error{"unknown Point format"};
    }
    return it;
  }

  auto format(const Point& point, std::format_context& context) const {
    if (json) {
      return std::format_to(context.out(), R"({{"x": {}, "y": {}}})", point.x,
                            point.y);
    }
    return std::format_to(context.out(), "Point(x={}, y={})", point.x, point.y);
  }
};

int main() {
  std::cout << std::format("[{}]", Point{-1, 2}) << '\n';
  std::cout << std::format("[{:j}]", Point{0, 0}) << '\n';
}
```

Output:

```text
[Point(x=-1, y=2)]
[{"x": 0, "y": 0}]
```

Doubled braces `{{` and `}}` print literal braces. Rejecting an unknown
specifier keeps typos such as `{:J}` from being silently ignored. C++23 adds
`std::print` and `std::println`, which format directly to standard output.

#### Try it now [Core live] — predict the format (3 minutes)

Predict `std::format("{} / {:j} / {:>6.2f}|", Point{10, 20}, Point{10, 20},
3.14159)`. What happens with `"{:q}"`?

<details>
<summary>Reveal solution</summary>

Terminal output when the string is printed:

```text
Point(x=10, y=20) / {"x": 10, "y": 20} /   3.14|
```

`{:q}` is rejected. With a literal format string `parse` runs at compile time,
so reaching the `throw` makes the program fail to compile. GCC reports
`expression '<throw-expression>' is not a constant expression` and points at the
`throw std::format_error` line.

</details>

---

### 13. Calling C++ from Python

The 2025 Week 15 notebook used **pybind11** to compile C++ functions into a
Python module. The pattern is common in scientific and machine-learning
libraries: Python organizes the work and C++ runs the tight loop.

Complete extension module, saved as `fastmath.cpp`. It has no `main`: Python
loads the compiled module and calls its functions.

```cpp
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include <cmath>
#include <cstdint>
#include <vector>

double FrobeniusNorm(const std::vector<double>& values) {
  double sum_of_squares = 0.0;
  for (const double value : values) {
    sum_of_squares += value * value;
  }
  return std::sqrt(sum_of_squares);
}

std::vector<std::uint8_t> Invert(const std::vector<std::uint8_t>& pixels) {
  std::vector<std::uint8_t> result;
  result.reserve(pixels.size());
  for (const std::uint8_t pixel : pixels) {
    result.push_back(static_cast<std::uint8_t>(255 - pixel));
  }
  return result;
}

PYBIND11_MODULE(fastmath, module) {
  module.doc() = "Small C++ functions exposed to Python";
  module.def("frobenius_norm", &FrobeniusNorm);
  module.def("invert", &Invert);
}
```

Build and call it (requires `pip install pybind11`):

```sh
c++ -O2 -std=c++17 -Wall -Wextra -shared -fPIC \
  $(python3 -m pybind11 --includes) fastmath.cpp \
  -o fastmath$(python3-config --extension-suffix)
python3 -c "import fastmath; print(fastmath.frobenius_norm([3.0, 4.0]), fastmath.invert([0, 100, 255]))"
```

In Google Colab, `python3` in a shell cell is not always the Python that runs
the notebook. The headers, the `pybind11` package, and the file-name suffix must
all match the notebook kernel, or `import fastmath` fails with
`ModuleNotFoundError`. First check the kernel version in a Python cell:

```python
import sys
print(sys.version)
```

The cells below assume Python 3.13; replace every `3.13` with the version
printed above. Save the source with a `%%writefile fastmath.cpp` cell holding
the module above, then build it in a `%%bash` cell:

```sh
%%bash
# Install pybind11 and the Python 3.13 headers to match the kernel.
pip3.13 install pybind11 --quiet
sudo apt-get update -y && sudo apt-get install -y python3.13-dev --quiet

# Compile the extension for Python 3.13.
c++ -O2 -std=c++17 -Wall -Wextra -shared -fPIC \
  $(python3.13 -m pybind11 --includes) fastmath.cpp \
  -o fastmath$(python3.13-config --extension-suffix)

# Check that the library was generated.
ls -l fastmath*
```

Then import it in a Python cell:

```python
import glob
import os
import sys

print("Notebook Python version:", sys.version)
print("Files matching fastmath*:", glob.glob("fastmath*"))

sys.path.append(os.getcwd())
try:
    import fastmath
    print(fastmath.frobenius_norm([3.0, 4.0]), fastmath.invert([0, 100, 255]))
except ModuleNotFoundError as error:
    print("Import failed:", error)
```

Python loads a module only once per session. After rebuilding `fastmath.cpp`,
choose **Runtime → Restart session** before importing it again.

The boundary has the same questions as every earlier ownership boundary:

- **Copying:** with `pybind11/stl.h`, a Python list is converted into a new
  `std::vector`, and the returned vector is converted into a new Python list.
  The notebook's NumPy version used `py::array_t` and a buffer view to avoid
  those copies, which matters for a 12-million-pixel image.
- **Ownership:** the C++ vectors live only for the call; Python owns the
  returned list. Returning a pointer or reference into a temporary would dangle.
- **Validation:** pybind11 rejects arguments it cannot convert. `invert([256])`
  raises `TypeError` before the C++ function runs, because `256` does not fit in
  `std::uint8_t`. C++ exceptions such as `std::invalid_argument` are translated
  into Python exceptions.
- **Casts:** if you adapt the notebook's NumPy version, write
  `static_cast<unsigned char*>(buf.ptr)` instead of its C-style cast
  `(unsigned char*)buf.ptr`; `static_cast` refuses unrelated pointer
  conversions.

Speedups come from moving the *loop* into C++. A single call that does little
work is dominated by conversion overhead.

#### Try it now [Core live] — trace the boundary (4 minutes)

For `fastmath.invert([0, 100, 255])`, list every container that is created,
who owns it, and what Python prints. What happens for `fastmath.invert([256])`?

<details>
<summary>Reveal solution</summary>

Python owns the argument list. pybind11 builds a temporary
`std::vector<std::uint8_t>`, `Invert` builds a second vector `result`, and
pybind11 converts `result` into a new Python list that Python then owns. Both
vectors are destroyed when the call returns. Terminal output:

```text
[255, 155, 0]
```

`invert([256])` raises `TypeError` during argument conversion, so no C++ code
runs.

</details>

---

### 14. Parallel loops and the GPU

The notebook computed a Frobenius norm, the square root of a sum of squares,
with **OpenMP**. One pragma asks the compiler to split the loop among threads:

```cpp
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <vector>

int main() {
  const std::vector<std::int64_t> values(1'000'000, 3);
  std::int64_t sum_of_squares = 0;
#pragma omp parallel for reduction(+ : sum_of_squares)
  for (std::size_t i = 0; i < values.size(); ++i) {
    sum_of_squares += values[i] * values[i];
  }
  std::cout << sum_of_squares << '\n';
}
```

Output:

```text
9000000
```

Without `reduction`, every thread would read and write the same
`sum_of_squares` at once. That is a **data race**, which is undefined behavior,
and in practice loses updates. `reduction(+ : sum_of_squares)` gives each
thread a private sum starting at zero and adds the partial sums at the end,
which is the parallel `reduce` from Hour 2 again.

Compile with `-fopenmp`. Without that flag the pragma is ignored
(`-Wall` reports `ignoring '#pragma omp parallel'`) and the loop runs serially
with the same result, which makes the serial build a convenient test oracle.

The notebook's **CUDA** kernel computed the same norm on a GPU with thousands
of threads. Each thread summed a strided slice, threads in a warp combined
their sums, each block combined its warps in shared memory, and one atomic
addition per block produced the total. The structure is the same partial-sums
idea at three levels. CUDA needs an NVIDIA GPU and the `nvcc` compiler, so the
course presents it only as a reading example.

#### Try it now [Core live] — find the race (4 minutes)

`values` holds one million copies of `3` as `std::int64_t`. What does the loop
print with the `reduction` clause, without `-fopenmp`, and with `-fopenmp` but
no `reduction` clause?

<details>
<summary>Reveal solution</summary>

With the clause, and also when compiled without `-fopenmp`, the terminal output
is:

```text
9000000
```

Without the clause but with `-fopenmp`, the loop has a data race. Its behavior
is undefined; in practice it usually prints a smaller, run-dependent number
because concurrent updates overwrite each other. Integers make the correct
answer exact; with `double`, even the correct parallel version may differ from
the serial one in the last digits, as with `std::reduce`.

</details>

---

### Hour 3 reading studio

Open [`examples_cpp20.cpp`](examples_cpp20.cpp). Change the prime pipeline to
`take(3)`, add a `Money` formatter that prints cents as `$1.50`, and make
`SumAll<Point>` fail on purpose to read the concept diagnostic. Record the
compiler command for each change.

#### Try it now [Extension] — C++23 preview (8 minutes)

This complete program needs a C++23 standard library, such as GCC 14 or newer
(`g++-14 -std=c++23`). Predict its output.

```cpp
#include <cstddef>
#include <print>
#include <ranges>
#include <string>
#include <vector>

class Storage {
 public:
  template <class Self>
  auto&& At(this Self&& self, std::size_t index) {
    return std::forward<Self>(self).data_.at(index);
  }

 private:
  std::string data_ = "C++23";
};

int main() {
  auto fib = [](this auto&& self, int n) -> int {
    return n <= 1 ? n : self(n - 1) + self(n - 2);
  };
  auto gcd = [](this auto&& self, int a, int b) -> int {
    return b == 0 ? a : self(b, a % b);
  };
  std::println("fib(10) = {}, gcd(105, 70) = {}", fib(10), gcd(105, 70));

  Storage storage;
  storage.At(0) = 'c';
  const Storage fixed;
  std::println("{} {}", storage.At(0), fixed.At(0));

  const std::vector<std::string> names{"Alice", "Bob", "Carol"};
  const std::vector<int> scores{85, 92, 78};
  for (const auto& [rank, name, score] :
       std::views::zip(std::views::iota(1), names, scores)) {
    std::println("{}. {} {}", rank, name, score);
  }
  const auto even_squares =
      std::views::iota(1, 11) |
      std::views::filter([](int n) { return n % 2 == 0; }) |
      std::views::transform([](int n) { return n * n; }) |
      std::ranges::to<std::vector>();
  for (const int value : even_squares) {
    std::print("{} ", value);
  }
  std::println("");
}
```

<details>
<summary>Reveal solution</summary>

Terminal output:

```text
fib(10) = 55, gcd(105, 70) = 35
c C
1. Alice 85
2. Bob 92
3. Carol 78
4 16 36 64 100 
```

- **Deducing `this`:** `this Self&& self` makes the object an explicit
  parameter. One `At` serves both the mutable `storage` (returning `char&`)
  and the `const` `fixed` (returning `const char&`), replacing the usual pair
  of const and non-const overloads. The same syntax lets a lambda call itself.
- **`views::zip`** walks several ranges together and stops at the shortest;
  `iota(1)` supplies ranks.
- **`ranges::to`** materializes a lazy pipeline into a container.

`std::mdspan`, the notebook's multidimensional view, is also C++23 but is
missing from some standard libraries, including GCC 14's.

</details>

---

## Final project handoff — Choose tools by contract, not novelty

Before the Week 16 demo, apply this week's tools only where they make a
contract clearer:

- a pathfinding feature whose moves cost different amounts needs Dijkstra, not
  BFS, and a test with two routes whose step counts and costs disagree;
- a closed set of events or messages can become a `std::variant`, so the
  compiler finds unhandled alternatives;
- `const auto&` bindings remove accidental copies in loops; and
- C++20 features require changing the documented build standard for the whole
  team. Do not mix standards silently.

Thursday's lab is the feature freeze and demo rehearsal. New language features
are not a reason to reopen a frozen design.

#### Try it now [Extension] — audit one change (5 minutes)

A teammate proposes replacing the project's event-type `enum` and `switch`
with `std::variant` two days before feature freeze. List the evidence you would
require before accepting the change.

<details>
<summary>Reveal solution</summary>

Require: the existing event tests pass unchanged; a test or deliberate compile
failure shows that a missing alternative is caught; the project's documented
build standard still compiles it; the change is limited to one subsystem with a
clear rollback; and each team member can explain the visitor during the
individual check. Without that evidence, defer it until after the demo. This is
a review checklist; no output.

</details>

---

## Check yourself

1. Why can BFS return a valid but slower Bridge and Torch schedule?
2. What does a popped Dijkstra entry guarantee, and why must edge costs be
   nonnegative?
3. Why does `std::priority_queue` need lazy deletion?
4. What is the difference between `auto [a, b] = x;` and `auto& [a, b] = x;`?
5. Where is a variable declared in an `if` initializer visible?
6. Why does `Overloaded` need `using Ts::operator()...;`?
7. Why does `(... + args)` reject an empty pack while `(... && args)` accepts
   one?
8. When may `std::reduce` replace `std::accumulate`?
9. What does a C++20 concept change about a template error?
10. Which copies happen when pybind11 converts a Python list to
    `std::vector`?
11. What does the OpenMP `reduction` clause prevent?

<details>
<summary>Reveal solutions</summary>

1. BFS minimizes the number of crossings; several five-crossing plans exist and
   their total times differ.
2. No cheaper route to that state can appear later. A negative edge could
   lower the cost of an already-finished state.
3. It cannot decrease the priority of an entry already in the heap, so the
   algorithm pushes a cheaper duplicate and skips the outdated one.
4. The first copies `x` and names the copy's parts; the second names the parts
   of `x` itself.
5. In the condition and in both the `then` and `else` branches, but not after
   the `if` statement.
6. Each base class contributes its own `operator()`; without the
   using-declaration they would be ambiguous instead of one overload set.
7. `&&` has a defined empty result, `true`; `+` has no type-independent empty
   result, so the binary form with an initial value is required.
8. When the operation is associative and commutative and small floating-point
   differences are acceptable.
9. The error appears at the call, names the unsatisfied requirement, and does
   not point into the template body.
10. The list's elements are copied into a new vector; the returned vector is
    copied into a new list.
11. A data race on the shared accumulator: each thread sums privately and the
    partial results are combined once.

Items 1–11 are explanations and produce no terminal output.

</details>

---

## Summary

- Dijkstra's algorithm generalizes BFS to nonnegative weighted edges by using a
  priority queue and finalizing states when they are popped.
- Lazy deletion lets `std::priority_queue` simulate decreasing a priority.
- A compact state encoding with one source of truth simplifies both search and
  invariants.
- Structured bindings name parts of an object; the qualifiers decide between a
  copy and a reference.
- `std::variant` with an overloaded visitor handles a closed set of types by
  value and makes missing cases compile-time errors.
- Fold expressions apply an operator across a template pack; the binary form
  supplies the empty-pack value.
- `reduce` and `transform_reduce` may reorder work and require associative,
  commutative operations.
- C++20 ranges compose lazy views, concepts state template requirements, and
  `std::format` provides type-checked formatting.
- Calling C++ from Python and parallelizing loops reuse the same ownership,
  copying, and invariant questions as the rest of the course.

---

## Optional enrichment

These topics extend the lecture but are not part of the core route.

### A* search

A* orders the priority queue by `cost so far + h(state)`, where `h` estimates
the remaining cost without ever overestimating it. With `h = 0` it is
Dijkstra. For Bridge and Torch, one admissible estimate is the slowest time
among people still on the near side, because that person must cross at least
once.

### Modules and coroutines

C++20 **modules** replace textual `#include` with compiled interfaces
(`export module helloworld;` and `import helloworld;`). Compiler and build
system support is still uneven; the notebook needed GCC 13, `-fmodules-ts`, and
a separately compiled standard header. **Coroutines** let a function suspend
and resume, which suits generators and asynchronous input, but they require a
library type to be practical.

### Reading the CUDA reduction

The notebook kernel `frobeniusNormKernel` uses a grid-stride loop
(`for (int i = idx; i < n; i += stride)`) so a fixed number of threads can cover
any array size, `__shfl_down_sync` to add within a warp of 32 threads, a
`__shared__` array for one partial sum per warp, and `atomicAdd` once per
block. Read it as three nested reductions, and check it against a CPU result
with a tolerance, as the notebook did.

---

## References and source materials

- [2025 Week 12 notebook (Colab)](https://colab.research.google.com/drive/1ptTly6n8Aplezu-3jUSrFZkeSW7UOdq4)
  — containers for Water Jugs
- [2025 Week 13 notebook (Colab)](https://colab.research.google.com/drive/1193hkL5wgE4RY4zmSHNLs4XXay0gktfM)
  — missionaries and cannibals, Bridge and Torch
- [2025 Week 14 notebook (Colab)](https://colab.research.google.com/drive/1CEwhynoePTk_ZG6pgAxJH4mMqsQsZyzu)
  — C++17 and C++20 features
- [2025 Week 15 notebook (Colab)](https://colab.research.google.com/drive/13XPLLqREO3teVwhwPjIffyPfy6NSOQvf)
  — pybind11, OpenMP, CUDA, and C++23
- [Missionary and Torch](<https://github.com/htchen/i2p-nthu/blob/master/程式設計二/week%2016%20Missionary%20and%20Torch/week%2016%20Missionary%20and%20Torch.md>)
- [cppreference: structured binding](https://en.cppreference.com/w/cpp/language/structured_binding),
  [fold expressions](https://en.cppreference.com/w/cpp/language/fold),
  [ranges](https://en.cppreference.com/w/cpp/ranges),
  [concepts](https://en.cppreference.com/w/cpp/language/constraints)
- [pybind11 documentation](https://pybind11.readthedocs.io/)
