# Week 14 Lecture Notes — Graphs and State-Space Search in Modern C++

> December 8, 2026 · Source lineage: previous path-finding, Water Jugs,
> Missionary/Torch notes and the 2025 Week 11–13 problem-solving notebooks

> Python bridge: [Python Contrast Companion for Week 14](week14_python_companion.md)

---

## Student route

- **Core:** trace DFS on an adjacency list, implement geometric connected
  components, trace multi-source BFS by layers, and model a small puzzle as an
  implicit graph.
- **Practice:** the [Week 14 exercise](lecture_exercises/week14_ex.md) and starter
  provide one scaffold for each hour, including geometric DFS. The
  [complete example](examples.cpp) supplies adjacent graph-search references but
  intentionally leaves that exercise implementation undisclosed.
- **Robustness notes:** malformed-input checks and arithmetic bounds matter, but
  first verify the visited-set, frontier, and component invariants on small valid
  inputs.
- **Python bridge:** use the companion when container syntax obscures the graph
  algorithm shared by both languages.

---

## Learning objectives

By the end of this lecture, you should be able to:

1. Model an explicit graph with an adjacency list.
2. Implement depth-first and breadth-first search with STL containers.
3. Reconstruct a shortest unweighted path and return expected absence with `optional`.
4. Model a puzzle as an implicit state graph.
5. Separate state representation, successor generation, and search policy.
6. Model proximity data as an implicit graph and classify connected components
   without constructing every edge explicitly.
7. Use multi-source BFS to compute simultaneous arrival times and detect
   required cells that no source can reach.

---

## Three-hour plan

| Hour | Main question | In-class production |
|------|---------------|---------------------|
| 1 | How do graph representations change traversal code and cost? | Compare explicit and geometric implicit graphs with DFS components |
| 2 | Why does BFS find shortest unweighted distances? | Trace single- and multi-source frontier layers and aggregate target times |
| 3 | How does a puzzle become an implicit graph with explainable actions? | Implement and test a Water Jugs solver |

Each hour alternates explanation, frontier and visited-state traces, live
coding, and short practice. Exercises labelled **Core live** belong to the
planned classroom route. Exercises labelled **Extension** may move to the lab
or independent study when the class needs more time.

### Inline practice routine

For each **Try it now** activity:

1. predict the visit order, queue contents, distance matrix, path, or compiler
   decision before running code;
2. state the search invariant: what *visited*, the frontier, or a component
   guarantees at that moment;
3. compile valid examples with
   `c++ -std=c++17 -Wall -Wextra -Wpedantic`;
4. compare the observation with the hidden solution; and
5. explain which behavior is a general graph-search idea and which part is
   specific C++ container syntax.

Only the question is visible initially. Expand **Reveal solution** after making
an attempt. Every solution identifies whether its text is terminal output, a
queue/visited trace, or a design explanation with no output. Unless a problem
says otherwise, examine adjacency lists in alphabetical order so that traces
are deterministic.

- **Core live:** part of the planned in-class route.
- **Extension:** additional practice for the lab or later review.

The core-live activities total about 19 minutes in Hour 1, 19 minutes in Hour
2, and 19 minutes in Hour 3. The remaining time is for explanation, live
coding, questions, transitions, and a short break.

Every C++ block in this note is a complete program with its own headers and
`main`, so you can copy any one into a file and compile it. Definitions such as
`Graph`, `State`, and `Successors` are therefore repeated; read the repetition
as the price of a block you can run. Each `main` demonstrates its own section
on an input that does not give away the next **Try it now** answer. The same
material, assembled once, is [`examples.cpp`](examples.cpp). When a **Try it
now** solution reports terminal output, it includes the complete program that
produced it.

---

## Hour 1 — Graph representation and depth-first exploration

> **Hour 1 route:** [Graph vocabulary](#1-graph-vocabulary)
> → [Adjacency-list representation](#2-adjacency-list-representation)
> → [Depth-first search](#3-depth-first-search)
> → [Geometric proximity defines an implicit graph](#4-geometric-proximity-defines-an-implicit-graph)
> → [Squared distance and integer safety](#squared-distance-and-integer-safety)
> → [Component sweep and size classification](#component-sweep-and-size-classification)
> → [graph lab](#hour-1-graph-lab)

> **Core implementation:** build the geometric connected-component DFS. The
> explicit adjacency-list DFS below supplies the traversal skeleton; alternative
> representations and iterative DFS are optional reading after the summary.

This week combines earlier tools. A `vector<vector<int>>` adjacency list and a
`queue` are the Week 11 containers; the *visited* record is the same kind of
lifetime and invariant discipline as Week 9; and the unit tests ask you to
separate the model from input and output as in Week 8. Recursive DFS extends
the Week 6 tree traversals to structures that may contain cycles. Puzzle states
are small Rule-of-Zero value types from Week 12, and the interchangeable search
policy (BFS, DFS, or a weighted variant) plays the role of the Week 13 strategy.
The search algorithms themselves introduce no new C++ syntax, so concentrate on
what each data structure guarantees at every step.

### 1. Graph vocabulary

A graph consists of vertices and edges. Edges may be directed or undirected,
weighted or unweighted.

- A **path** is a sequence of vertices connected by edges.
- A **cycle** returns to an earlier vertex.
- Two vertices are **connected** if a path exists between them.
- The **distance** in an unweighted graph is the fewest edges in a path.

Trees are graphs with additional structure. General graphs may contain cycles,
so traversal needs a visited set.

Use this graph for the DFS and BFS traces below. Assume each adjacency list is
examined alphabetically:

```mermaid
flowchart TD
    A((A)) --- B((B))
    A --- C((C))
    B --- D((D))
    B --- E((E))
    C --- E
    C --- F((F))
```

The extra `C-E` edge makes a cycle. A traversal must therefore distinguish an
edge to an unseen vertex from an edge back to a vertex already discovered.

---

### 2. Adjacency-list representation

> **Robustness extension:** the rollback in `AddUndirectedEdge` demonstrates a
> strong failure guarantee. For the graph-search core, assume validated input
> and focus on adjacency, visited state, and traversal invariants.

For integer vertices `0 .. n-1`:

```cpp
#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <vector>

using Graph = std::vector<std::vector<int>>;

void AddUndirectedEdge(Graph& graph, int a, int b) {
  if (a < 0 || b < 0) throw std::out_of_range{"negative vertex"};
  const auto first = static_cast<std::size_t>(a);
  const auto second = static_cast<std::size_t>(b);
  if (first >= graph.size() || second >= graph.size()) {
    throw std::out_of_range{"vertex outside graph"};
  }

  graph[first].push_back(b);
  try {
    graph[second].push_back(a);
  } catch (...) {
    graph[first].pop_back();
    throw;
  }
}

int main() {
  // Vertices A..F are 0..5: edges A-B, A-C, B-D, B-E, C-E, C-F.
  Graph graph(6);
  const int edges[][2]{{0, 1}, {0, 2}, {1, 3}, {1, 4}, {2, 4}, {2, 5}};
  for (const auto& edge : edges) {
    AddUndirectedEdge(graph, edge[0], edge[1]);
  }
  for (std::size_t vertex = 0; vertex < graph.size(); ++vertex) {
    std::cout << static_cast<char>('A' + vertex) << ':';
    for (const int neighbor : graph[vertex]) {
      std::cout << ' ' << static_cast<char>('A' + neighbor);
    }
    std::cout << '\n';
  }
  try {
    AddUndirectedEdge(graph, 0, 6);
  } catch (const std::out_of_range& error) {
    std::cout << "rejected: " << error.what() << '\n';
  }
}
```

Output:

```text
A: B C
B: A D E
C: A E F
D: B
E: B C
F: C
rejected: vertex outside graph
```

Each undirected edge appears in both endpoint lists, and an invalid endpoint
leaves the graph unchanged.

An adjacency matrix uses O(V²) storage and gives O(1) edge queries. An adjacency
list uses O(V + E) storage and iterates neighbors efficiently. Choose based on
density and operations.

Validate external vertex numbers before converting them to vector indices.

#### Try it now [Core live] — choose a representation (3 minutes)

A map has `V = 1000` vertices and `E = 3000` undirected edges. Estimate the
number of stored entries for an adjacency matrix and for an adjacency list. Which
has cheaper neighbor iteration, and what query is cheaper in the matrix?

<details>
<summary>Reveal solution</summary>

The matrix stores `V × V = 1,000,000` entries. The adjacency list stores
`V` vectors and `2E = 6,000` neighbor entries, so about 7,000 values in all.
Iterating the neighbors of one vertex costs O(degree) in the list but O(V) in the
matrix. The matrix gives an O(1) test of whether a specific edge exists. For a
sparse graph where traversal dominates, the adjacency list is the better choice.
This is a size estimate; no program output is implied.

</details>

---

### 3. Depth-first search

```cpp
#include <iostream>
#include <vector>

using Graph = std::vector<std::vector<int>>;

void DfsVisit(const Graph& graph, int vertex, std::vector<char>& visited) {
  visited.at(vertex) = 1;
  for (int neighbor : graph.at(vertex)) {
    if (!visited.at(neighbor)) {
      DfsVisit(graph, neighbor, visited);
    }
  }
}

bool ReachableDfs(const Graph& graph, int start, int goal) {
  std::vector<char> visited(graph.size(), 0);
  DfsVisit(graph, start, visited);
  return visited.at(goal);
}

int main() {
  // The example graph A..F (0..5) plus an isolated vertex G (6).
  const Graph graph{{1, 2}, {0, 3, 4}, {0, 4, 5}, {1}, {1, 2}, {2}, {}};
  std::cout << std::boolalpha << ReachableDfs(graph, 0, 5) << ' '
            << ReachableDfs(graph, 3, 5) << ' ' << ReachableDfs(graph, 0, 6)
            << '\n';
}
```

Output:

```text
true true false
```

`D` reaches `F` through `B`, `A`, and `C`; the isolated vertex `G` is never
marked.

Each `char` stores only the states zero and one here. This avoids
`std::vector<bool>`, a specialized container whose element access returns a
proxy object rather than an ordinary `bool&`; that exception is unnecessary
for learning DFS.

DFS explores one branch deeply before backtracking. It is useful for reachability,
connected components, cycle-related algorithms, and exhaustive backtracking.
Its recursion depth can be O(V); an explicit `std::stack` avoids call-stack limits.

On the example graph, alphabetical neighbor order discovers
`A, B, D, E, C, F`. The call stack explains why DFS reaches `D` before it ever
examines `A`'s second neighbor `C`:

```mermaid
sequenceDiagram
    participant A
    participant B
    participant D
    participant E
    participant C
    participant F
    A->>B: discover B
    B->>D: discover D
    D-->>B: no unseen neighbor, return
    B->>E: discover E
    E->>C: discover C
    C->>F: discover F
    F-->>C: return
    C-->>E: return
    E-->>B: return
    B-->>A: return
```

When the traversal sees an edge to an already visited vertex, such as `C-A` or
`C-E`, it does not recurse again. The recursive calls shown above are exactly
the active DFS stack; returns remove frames in reverse order.

#### Try it now [Core live] — predict the DFS order (4 minutes)

Using the example graph (edges `A-B`, `A-C`, `B-D`, `B-E`, `C-E`, `C-F`) and
alphabetical neighbor order, predict the vertex order printed by a DFS that
prints a vertex when it is discovered. What would happen if `visited` were
omitted?

<details>
<summary>Reveal solution</summary>

A complete program:

```cpp
#include <iostream>
#include <vector>

using Graph = std::vector<std::vector<int>>;

void PrintDfs(const Graph& graph, int vertex, std::vector<char>& visited) {
  visited.at(vertex) = 1;
  std::cout << static_cast<char>('A' + vertex) << ' ';  // print at discovery
  for (int neighbor : graph.at(vertex)) {
    if (!visited.at(neighbor)) {
      PrintDfs(graph, neighbor, visited);
    }
  }
}

int main() {
  // A..F are 0..5; every neighbor list is in alphabetical order.
  const Graph graph{{1, 2}, {0, 3, 4}, {0, 4, 5}, {1}, {1, 2}, {2}};
  std::vector<char> visited(graph.size(), 0);
  PrintDfs(graph, 0, visited);
  std::cout << '\n';
}
```

Terminal output:

```text
A B D E C F 
```

`A` discovers `B`, then `B` discovers `D`; `D` has no unseen neighbor, so it
returns to `B`, which discovers `E`; `E` discovers `C` (through the `C-E`
edge), and `C` discovers `F`. `A`'s second neighbor `C` is already visited when
`A` finally examines it. Without a visited set the very first edge would loop:
`A` calls `B`, whose first neighbor is `A` again, so the calls `A, B, A, B, ...`
would recurse until the call stack overflowed. Every undirected edge is a path
back to the vertex it came from.

</details>

---

### 4. Geometric proximity defines an implicit graph

Suppose monitoring stations have integer coordinates. Two stations can
communicate directly when their Euclidean distance is at most a configured
radius. Model each station as a vertex and the proximity relation as an
undirected edge.

The graph need not be stored as an adjacency list. A DFS at station `u` can
consider every unvisited station `v` and apply a neighbor predicate. This saves
an explicit O(V²) matrix, but it does **not** make the computation linear: every
visited vertex may scan all V candidates, so the straightforward traversal
performs O(V²) proximity checks and uses O(V) auxiliary state.

Connectivity is transitive, while direct proximity is not. If `A` reaches `B`
and `B` reaches `C`, all three are in one component even when `A` is farther
than the radius from `C`. Draw edges first; do not classify groups by distance
from one chosen representative.

#### Try it now [Core live] — evaluate the neighbor predicate (4 minutes)

For radius `5`, evaluate `dx*dx + dy*dy <= radius*radius` for the pairs
`(0,0)-(3,4)`, `(0,0)-(4,4)`, `(0,0)-(0,0)` with radius `0`, and `(0,0)-(6,8)`.
Which pairs are adjacent? If `(0,0)-(3,4)` and `(3,4)-(6,8)` are adjacent, is
`(0,0)-(6,8)` in the same component?

<details>
<summary>Reveal solution</summary>

A complete program:

```cpp
#include <iostream>
#include <stdexcept>

struct Point {
  int x;
  int y;
};

bool WithinRadius(Point left, Point right, int radius) {
  if (radius < 0) throw std::invalid_argument{"negative radius"};
  const long long dx = static_cast<long long>(left.x) - right.x;
  const long long dy = static_cast<long long>(left.y) - right.y;
  return dx * dx + dy * dy <= static_cast<long long>(radius) * radius;
}

int main() {
  std::cout << WithinRadius({0, 0}, {3, 4}, 5) << ' '
            << WithinRadius({0, 0}, {4, 4}, 5) << ' '
            << WithinRadius({0, 0}, {0, 0}, 0) << ' '
            << WithinRadius({0, 0}, {6, 8}, 5) << '\n';
  std::cout << WithinRadius({0, 0}, {3, 4}, 5) << ' '
            << WithinRadius({3, 4}, {6, 8}, 5) << '\n';
}
```

Terminal output:

```text
1 0 1 0
1 1
```

The first line answers the four pairs; the second checks both links of the
chain:

| Pair | Squared distance | Compared with | Adjacent |
|------|------------------|---------------|----------|
| `(0,0)-(3,4)` | 25 | 25 | yes (exactly on the boundary) |
| `(0,0)-(4,4)` | 32 | 25 | no |
| `(0,0)-(0,0)`, radius 0 | 0 | 0 | yes |
| `(0,0)-(6,8)` | 100 | 25 | no |

Yes: the two adjacent pairs form the path `(0,0)-(3,4)-(6,8)`, so all three
stations are connected even though the endpoints are 10 apart. Connectivity is
transitive; direct proximity is not.

</details>

---

### Squared distance and integer safety

Comparing squared distances avoids floating-point square roots:

```text
dx * dx + dy * dy <= radius * radius
```

The comparison is equivalent for a nonnegative radius, but only if the integer
arithmetic itself is valid. Subtraction and multiplication occur in the operand
type, so widening after `dx * dx` is too late. Derive the maximum possible
coordinate difference from the input contract, choose a sufficiently wide
signed type, and widen before subtracting and multiplying. Also reject a
negative radius rather than treating its square as meaningful.

Unit-test the neighbor predicate independently with identical points, exactly
on the boundary, just outside the boundary, negative coordinates, and the
largest permitted coordinates. When the published bounds do not fit safely in
64 bits, use checked arithmetic or a wider intermediate type.

#### Try it now [Core live] — widen before subtracting (4 minutes)

Coordinates lie in `[-10^9, 10^9]`. For the points `x = 10^9` and `x = -10^9`,
compute `dx` and `dx*dx + dy*dy` when `dy` also has the same extreme difference.
Which type is safe, and why is `static_cast<long long>(a - b)` still wrong when
`a` and `b` are `int`?

<details>
<summary>Reveal solution</summary>

A complete program:

```cpp
#include <iostream>

int main() {
  const int a = 1'000'000'000;
  const int b = -1'000'000'000;
  // Widen each operand first; static_cast<long long>(a - b) would subtract in
  // int and convert only afterward.
  const long long dx = static_cast<long long>(a) - b;
  const long long dy = dx;  // the same extreme difference
  std::cout << dx << ' ' << dx * dx + dy * dy << '\n';
}
```

Terminal output:

```text
2000000000 8000000000000000000
```

The coordinate difference is `2 * 10^9`. That value narrowly fits in a 32-bit
`int` (maximum about `2.147 * 10^9`), but `dx*dx` is about `4 * 10^18` and
overflows `int` immediately; with slightly larger bounds even the subtraction
would overflow. In 64-bit arithmetic `dx*dx + dy*dy` is
`8,000,000,000,000,000,000`, below the largest `long long` value
`9,223,372,036,854,775,807`, so this contract fits. Casting *after* `a - b` is
too late for `int` operands: the subtraction has already been performed in `int`.
Convert each operand first, as in `static_cast<long long>(a) - b`.

</details>

---

### Component sweep and size classification

One DFS marks exactly the vertices in the start vertex's connected component.
An outer sweep starts a traversal only at an unvisited vertex, so each such
start discovers one new component. The traversal may return its component size
or append visited vertices to a component record.

The invariant is:

```text
before the next outer iteration, every previously encountered vertex belongs
to exactly one completed component and is marked visited
```

This supports classifications such as singleton stations versus multi-station
networks. A singleton is a component of size one, not merely a vertex whose
first few candidate checks found no neighbor.

Mark a vertex visited when the traversal discovers it, before exploring its
neighbors. Marking later permits cycles to rediscover the same vertex and can
cause repeated work or unbounded recursion. Recursive DFS may reach depth V on
a chain, so an explicit stack is the robust choice when V can be large.

#### Try it now [Core live] — count components with a sweep (4 minutes)

Stations are `(0,0)`, `(3,4)`, `(6,8)`, and `(20,20)`, with radius `5`. Predict
the component sizes in outer-sweep order. How many DFS starts occur, and why is
the last station a singleton rather than merely "no neighbor found so far"?

<details>
<summary>Reveal solution</summary>

A complete program:

```cpp
#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <vector>

struct Point {
  int x;
  int y;
};

using Graph = std::vector<std::vector<int>>;

bool WithinRadius(Point left, Point right, int radius) {
  if (radius < 0) throw std::invalid_argument{"negative radius"};
  const long long dx = static_cast<long long>(left.x) - right.x;
  const long long dy = static_cast<long long>(left.y) - right.y;
  return dx * dx + dy * dy <= static_cast<long long>(radius) * radius;
}

std::size_t DfsSize(const Graph& graph, int vertex,
                    std::vector<char>& visited) {
  visited.at(vertex) = 1;
  std::size_t size = 1;
  for (int neighbor : graph.at(vertex)) {
    if (!visited.at(neighbor)) {
      size += DfsSize(graph, neighbor, visited);
    }
  }
  return size;
}

int main() {
  const std::vector<Point> stations{{0, 0}, {3, 4}, {6, 8}, {20, 20}};
  const int radius = 5;

  // For clarity this program materializes the proximity edges first. The
  // exercise instead tests candidates on demand inside the DFS.
  const int count = static_cast<int>(stations.size());
  Graph graph(stations.size());
  for (int i = 0; i < count; ++i) {
    for (int j = i + 1; j < count; ++j) {
      if (WithinRadius(stations[i], stations[j], radius)) {
        graph[i].push_back(j);
        graph[j].push_back(i);
      }
    }
  }

  std::vector<char> visited(graph.size(), 0);
  for (int start = 0; start < count; ++start) {
    if (!visited[start]) {  // each new start is one new component
      std::cout << DfsSize(graph, start, visited) << ' ';
    }
  }
  std::cout << '\n';
}
```

Terminal output:

```text
3 1 
```

The sweep starts at `(0,0)` and the DFS marks the chain `(0,0)`, `(3,4)`,
`(6,8)`, giving size 3. The next unvisited station, `(20,20)`, starts a second
DFS; every other station was tested against it and none is within radius 5,
giving size 1. This program tests all pairs while building the edge lists; the
exercise performs the same tests on demand inside the DFS.
There are two DFS starts, one per component. A singleton is a *completed*
component of size one, determined after all candidates were checked.

</details>

---

### Hour 1 graph lab

First read an explicit undirected graph, reject invalid endpoints, and compute
connected components. Then receive a small point set and radius, draw the
implicit edges, and classify singleton and multi-vertex components without
materializing an adjacency matrix. Test isolated vertices, an exact-boundary
edge, a transitive chain, duplicate coordinates, and an empty graph.

#### Try it now [Extension] — plan the component tests (8 minutes)

Write the expected result for each test case named in the previous paragraph
before implementing the sweep.

<details>
<summary>Reveal solution</summary>

| Test | Input | Expected component sizes |
|------|-------|--------------------------|
| isolated vertices | three far-apart points | `1 1 1` |
| exact-boundary edge | `(0,0)`, `(3,4)`, radius 5 | `2` |
| transitive chain | `(0,0)`, `(3,4)`, `(6,8)`, radius 5 | `3` |
| duplicate coordinates | `(1,1)`, `(1,1)` | `2` (distance 0 is within any radius ≥ 0) |
| empty graph | no points | no components |
| invalid input | negative radius | rejected, not silently accepted |

Derive each expected value by hand from the edge definition, not by running the
implementation first. Then let a program check the plan. This complete program
runs every row of the table:

```cpp
#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

struct Point {
  int x;
  int y;
};

using Graph = std::vector<std::vector<int>>;

bool WithinRadius(Point left, Point right, int radius) {
  if (radius < 0) throw std::invalid_argument{"negative radius"};
  const long long dx = static_cast<long long>(left.x) - right.x;
  const long long dy = static_cast<long long>(left.y) - right.y;
  return dx * dx + dy * dy <= static_cast<long long>(radius) * radius;
}

std::size_t DfsSize(const Graph& graph, int vertex,
                    std::vector<char>& visited) {
  visited.at(vertex) = 1;
  std::size_t size = 1;
  for (int neighbor : graph.at(vertex)) {
    if (!visited.at(neighbor)) {
      size += DfsSize(graph, neighbor, visited);
    }
  }
  return size;
}

std::vector<std::size_t> ComponentSizes(const std::vector<Point>& points,
                                        int radius) {
  if (radius < 0) throw std::invalid_argument{"negative radius"};
  const int count = static_cast<int>(points.size());
  Graph graph(points.size());
  for (int i = 0; i < count; ++i) {
    for (int j = i + 1; j < count; ++j) {
      if (WithinRadius(points[i], points[j], radius)) {
        graph[i].push_back(j);
        graph[j].push_back(i);
      }
    }
  }
  std::vector<char> visited(points.size(), 0);
  std::vector<std::size_t> sizes;
  for (int start = 0; start < count; ++start) {
    if (!visited[start]) sizes.push_back(DfsSize(graph, start, visited));
  }
  return sizes;
}

void Report(const std::string& name, const std::vector<Point>& points,
            int radius) {
  std::cout << name << ':';
  try {
    const std::vector<std::size_t> sizes = ComponentSizes(points, radius);
    if (sizes.empty()) std::cout << " no components";
    for (const std::size_t size : sizes) std::cout << ' ' << size;
  } catch (const std::invalid_argument&) {
    std::cout << " rejected";
  }
  std::cout << '\n';
}

int main() {
  Report("isolated vertices", {{0, 0}, {100, 0}, {0, 100}}, 5);
  Report("exact-boundary edge", {{0, 0}, {3, 4}}, 5);
  Report("transitive chain", {{0, 0}, {3, 4}, {6, 8}}, 5);
  Report("duplicate coordinates", {{1, 1}, {1, 1}}, 0);
  Report("empty graph", {}, 5);
  Report("negative radius", {{0, 0}}, -1);
}
```

Terminal output:

```text
isolated vertices: 1 1 1
exact-boundary edge: 2
transitive chain: 3
duplicate coordinates: 2
empty graph: no components
negative radius: rejected
```

</details>

---

## Hour 2 — Breadth-first layers and shortest paths

> **Hour 2 route:** [Breadth-first search finds shortest unweighted paths](#5-breadth-first-search-finds-shortest-unweighted-paths)
> → [Layer invariant](#layer-invariant)
> → [Multi-source BFS: simultaneous starts](#multi-source-bfs-simultaneous-starts)
> → [From distances to a completion result](#from-distances-to-a-completion-result)
> → [Complexity](#6-complexity)
> → [checkpoint](#hour-2-checkpoint)

> **Core implementation:** implement multi-source grid BFS. Read the
> single-source `ShortestPath` as a reference for the queue/visited invariant;
> do not live-code both programs.

### 5. Breadth-first search finds shortest unweighted paths

```cpp
#include <algorithm>
#include <cstddef>
#include <iostream>
#include <optional>
#include <queue>
#include <stdexcept>
#include <vector>

using Graph = std::vector<std::vector<int>>;

constexpr int kUnseen = -1;  // parent of a vertex not yet discovered

void CheckVertex(const Graph& graph, int vertex) {
  if (vertex < 0 || static_cast<std::size_t>(vertex) >= graph.size()) {
    throw std::out_of_range{"vertex outside graph"};
  }
}

// Walks parent links back from goal to start, then reverses the result.
std::vector<int> ReconstructPath(const std::vector<int>& parent, int start,
                                 int goal) {
  std::vector<int> path{goal};
  while (path.back() != start) {
    path.push_back(parent.at(path.back()));
  }
  std::reverse(path.begin(), path.end());
  return path;
}

std::optional<std::vector<int>> ShortestPath(const Graph& graph, int start,
                                             int goal) {
  CheckVertex(graph, start);
  CheckVertex(graph, goal);

  std::vector<int> parent(graph.size(), kUnseen);
  std::queue<int> frontier;
  parent.at(start) = start;  // discovered, with no predecessor
  frontier.push(start);

  while (!frontier.empty()) {
    const int current = frontier.front();
    frontier.pop();
    if (current == goal) {
      return ReconstructPath(parent, start, goal);
    }
    for (const int next : graph.at(current)) {
      if (parent.at(next) == kUnseen) {
        parent.at(next) = current;  // mark before enqueue
        frontier.push(next);
      }
    }
  }
  return std::nullopt;  // every reachable vertex was processed
}

char VertexName(int vertex) {
  return static_cast<char>('A' + vertex);
}

void PrintPath(const Graph& graph, int start, int goal) {
  if (const auto path = ShortestPath(graph, start, goal)) {
    for (const int vertex : *path) {
      std::cout << VertexName(vertex);
    }
    std::cout << " (" << path->size() - 1 << " edges)\n";
  } else {
    std::cout << "no path to " << VertexName(goal) << '\n';
  }
}

int main() {
  // The example graph A..F (0..5) plus an isolated vertex G (6).
  const Graph graph{{1, 2}, {0, 3, 4}, {0, 4, 5}, {1}, {1, 2}, {2}, {}};
  PrintPath(graph, 0, 0);  // start == goal: a valid zero-edge path
  PrintPath(graph, 0, 6);  // expected absence
  try {
    PrintPath(graph, 0, 9);  // invalid input, not absence
  } catch (const std::out_of_range& error) {
    std::cout << "rejected: " << error.what() << '\n';
  }
}
```

Output:

```text
A (0 edges)
no path to G
rejected: vertex outside graph
```

The function has three boundaries. `CheckVertex` rejects invalid input, the BFS
loop discovers vertices layer by layer, and `ReconstructPath` turns parent links
into an ordered path. The search returns as soon as `goal` leaves the queue,
because its parent was fixed when it was first discovered.

As established in the Week 11 lecture notes, the optional result distinguishes
“no path exists” from every valid path, including one that starts at vertex
zero or uses zero edges because `start == goal`. An invalid vertex is a
different failure: it throws, so `std::nullopt` keeps exactly one meaning.

BFS processes vertices in nondecreasing distance from `start`. The first time a
vertex is discovered, its parent therefore defines a shortest path.

#### Try it now [Core live] — reconstruct from parents (5 minutes)

On the example graph with alphabetical neighbors, give the shortest path returned
by `ShortestPath` from `A` to `E`, from `A` to `F`, and from `A` to `D`. There are
two shortest paths to `E`: which does BFS select, and why?

<details>
<summary>Reveal solution</summary>

A complete program:

```cpp
#include <algorithm>
#include <cstddef>
#include <iostream>
#include <optional>
#include <queue>
#include <stdexcept>
#include <vector>

using Graph = std::vector<std::vector<int>>;

constexpr int kUnseen = -1;  // parent of a vertex not yet discovered

void CheckVertex(const Graph& graph, int vertex) {
  if (vertex < 0 || static_cast<std::size_t>(vertex) >= graph.size()) {
    throw std::out_of_range{"vertex outside graph"};
  }
}

// Walks parent links back from goal to start, then reverses the result.
std::vector<int> ReconstructPath(const std::vector<int>& parent, int start,
                                 int goal) {
  std::vector<int> path{goal};
  while (path.back() != start) {
    path.push_back(parent.at(path.back()));
  }
  std::reverse(path.begin(), path.end());
  return path;
}

std::optional<std::vector<int>> ShortestPath(const Graph& graph, int start,
                                             int goal) {
  CheckVertex(graph, start);
  CheckVertex(graph, goal);

  std::vector<int> parent(graph.size(), kUnseen);
  std::queue<int> frontier;
  parent.at(start) = start;  // discovered, with no predecessor
  frontier.push(start);

  while (!frontier.empty()) {
    const int current = frontier.front();
    frontier.pop();
    if (current == goal) {
      return ReconstructPath(parent, start, goal);
    }
    for (const int next : graph.at(current)) {
      if (parent.at(next) == kUnseen) {
        parent.at(next) = current;  // mark before enqueue
        frontier.push(next);
      }
    }
  }
  return std::nullopt;  // every reachable vertex was processed
}

int main() {
  // A..F are 0..5; every neighbor list is in alphabetical order.
  const Graph graph{{1, 2}, {0, 3, 4}, {0, 4, 5}, {1}, {1, 2}, {2}};
  for (const int goal : {4, 5, 3}) {  // E, F, D
    if (const auto path = ShortestPath(graph, 0, goal)) {
      for (const int vertex : *path) {
        std::cout << static_cast<char>('A' + vertex);
      }
      std::cout << ' ';
    }
  }
  std::cout << '\n';
}
```

Terminal output:

```text
ABE ACF ABD 
```

`E` is first discovered when `B` is processed, because `B` precedes `C` in the
queue; its stored parent is therefore `B` and the path is `A-B-E`. The
alternative `A-C-E` has the same length (two edges), so changing adjacency
order could select it without changing the distance. Reconstruction follows
parents from `goal` back to `start` and then reverses the vector.

</details>

---

### Layer invariant

When BFS begins processing distance `d`, every queued vertex has distance `d` or
`d+1`, and all vertices at smaller distance have been processed. Each newly
discovered neighbor has distance exactly one more than its parent. This is the
reason the first recorded parent yields a shortest edge-count path.

Trace queue, parent, and distance after every pop on a graph with two shortest
paths. The selected path depends on adjacency order, but its length does not.

Mark a vertex visited when it is enqueued, not when it is removed; otherwise
many frontier entries may duplicate the same vertex.

#### Try it now [Core live] — compare marking times (3 minutes)

If BFS marked a vertex only when it was removed from the queue, list the queue
after `A`, `B`, and `C` have been processed on the example graph. Which vertex
appears twice?

<details>
<summary>Reveal solution</summary>

This complete program reproduces the defect. It uses a `std::deque` only so
that the queue contents can be printed:

```cpp
#include <deque>
#include <iostream>
#include <vector>

using Graph = std::vector<std::vector<int>>;

int main() {
  // A..F are 0..5; every neighbor list is in alphabetical order.
  const Graph graph{{1, 2}, {0, 3, 4}, {0, 4, 5}, {1}, {1, 2}, {2}};
  std::vector<char> visited(graph.size(), 0);
  std::deque<int> frontier{0};  // a deque so that the queue can be printed

  for (int step = 0; step < 3; ++step) {
    const int current = frontier.front();
    frontier.pop_front();
    visited[current] = 1;  // the defect: marked only when removed
    for (int neighbor : graph[current]) {
      if (!visited[neighbor]) {
        frontier.push_back(neighbor);
      }
    }
    std::cout << "after " << static_cast<char>('A' + current) << ':';
    for (int vertex : frontier) {
      std::cout << ' ' << static_cast<char>('A' + vertex);
    }
    std::cout << '\n';
  }
}
```

Terminal output (the queue from front to back):

```text
after A: B C
after B: C D E
after C: D E E F
```

`B` enqueues `E`, but `E` stays unmarked while it waits in the queue. When `C`
is processed, its neighbor `E` therefore still looks unseen and is enqueued a
second time. Marking at enqueue makes the second discovery of `E` fail
immediately and keeps each vertex in the queue at most once.

</details>

For the same graph and neighbor order, BFS discovers `A, B, C, D, E, F` by
layers. Solid arrows are first-discovery parent edges; the dotted `C-E` edge
finds `E` already discovered and therefore does not enqueue it again:

```mermaid
flowchart TB
    subgraph layer0["distance 0"]
        A0["A (1)"]
    end
    subgraph layer1["distance 1"]
        B1["B (2)"]
        C1["C (3)"]
    end
    subgraph layer2["distance 2"]
        D2["D (4)"]
        E2["E (5)"]
        F2["F (6)"]
    end
    A0 --> B1
    A0 --> C1
    B1 --> D2
    B1 --> E2
    C1 -. "already discovered" .-> E2
    C1 --> F2
```

| After processing | Queue from front to back |
|------------------|--------------------------|
| initial seed | `A` |
| `A` | `B, C` |
| `B` | `C, D, E` |
| `C` | `D, E, F` |
| `D`, then `E`, then `F` | eventually empty |

The queue retains all earlier-layer work ahead of later-layer work. That FIFO
ordering is the operational reason BFS cannot reach distance two before it has
processed every queued vertex at distance one.

---

### Multi-source BFS: simultaneous starts

Suppose several rescue stations begin operating at time zero and each move to
one orthogonally adjacent open grid cell per minute. Running a separate BFS from
every station repeats work. Instead, initialize one FIFO queue with **all**
stations at distance zero, mark every one discovered, and then perform ordinary
BFS.

For a proof, imagine adding a super-source with one unweighted edge to every
real source. Ordinary BFS distance from that vertex, minus one, is:

```text
minimum distance from any real source to that cell
```

Seeding all real sources directly at distance zero performs that subtraction
implicitly without adding a vertex to the implementation.

The layer invariant still holds. All initial sources occupy layer zero; their
previously unseen neighbors enter layer one; then layer two, and so on. Source
insertion order may change which equally near source is considered the parent,
but not the distance.

For a grid, keep the input representation separate from search state:

- the grid says whether a cell is blocked, open, a source, or a required target;
- a distance matrix starts at an `unseen` sentinel;
- the queue stores coordinates whose shortest distance is already known;
- four direction offsets generate candidate neighbors.

For each candidate, check row bounds, column bounds, traversability, and unseen
status **before** enqueueing it. Set its distance when it is enqueued. This
ensures that every reachable cell enters the queue once and avoids using a
mutated input character as both terrain and visited state.

In C++17, a coordinate may be represented by `std::pair<int, int>` and unpacked
with a structured binding, `auto [row, column] = frontier.front();`. This
program seeds two sources and prints the final distance matrix:

```cpp
#include <iostream>
#include <queue>
#include <string>
#include <utility>
#include <vector>

int main() {
  // Two sources (S) at simultaneous time zero; '#' is a wall.
  const std::vector<std::string> grid{"S.#", "...", "#.S"};
  const int rows = static_cast<int>(grid.size());
  const int columns = static_cast<int>(grid.front().size());
  constexpr int kUnseen = -1;
  std::vector<std::vector<int>> distance(rows,
                                         std::vector<int>(columns, kUnseen));
  std::queue<std::pair<int, int>> frontier;
  for (int row = 0; row < rows; ++row) {
    for (int column = 0; column < columns; ++column) {
      if (grid[row][column] == 'S') {
        distance[row][column] = 0;
        frontier.push({row, column});
      }
    }
  }

  constexpr int kDirections[4][2]{{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  while (!frontier.empty()) {
    auto [row, column] = frontier.front();
    frontier.pop();
    for (const auto& direction : kDirections) {
      const int next_row = row + direction[0];
      const int next_column = column + direction[1];
      if (next_row >= 0 && next_row < rows && next_column >= 0 &&
          next_column < columns && grid[next_row][next_column] != '#' &&
          distance[next_row][next_column] == kUnseen) {
        distance[next_row][next_column] = distance[row][column] + 1;
        frontier.push({next_row, next_column});
      }
    }
  }

  for (const auto& line : distance) {
    for (const int value : line) {
      std::cout << ' ' << value;
    }
    std::cout << '\n';
  }
}
```

Output:

```text
 0 1 -1
 1 2 1
 -1 1 0
```

Both sources start at distance `0`, the walls keep `-1`, and the center is two
steps from either source.

Distance usually belongs in the distance matrix rather than in every queue
entry. That makes the discovery invariant visible and leaves the grid available
for later validation or rendering. If a sparse problem genuinely needs more
metadata in each queue item, prefer a small named `struct` when positional
`tuple<int, int, int>` fields would obscure which integer means what.

Trace the small map below with two sources and two required targets, one of
which must detour around a wall. Record the queue by layers and the distance
matrix after each layer. Then add one wall below the upper target and identify
exactly which result changes.

#### Try it now [Core live] — trace multi-source layers (6 minutes)

For this map (`S` source, `T` required target, `#` wall, `.` open), compute the
final distance matrix with all sources at distance zero:

```text
S.#T
..#.
S..T
```

Which layer first reaches the upper `T`, and how does the answer change if the
open cell directly below it were a wall?

<details>
<summary>Reveal solution</summary>

A complete program:

```cpp
#include <cstddef>
#include <iostream>
#include <queue>
#include <string>
#include <utility>
#include <vector>

constexpr int kUnseen = -1;
using DistanceGrid = std::vector<std::vector<int>>;

// Seeds every 'S' cell at distance zero; '#' is a wall.
DistanceGrid MultiSourceDistances(const std::vector<std::string>& grid) {
  const int rows = static_cast<int>(grid.size());
  const int columns = static_cast<int>(grid.front().size());
  DistanceGrid distance(rows, std::vector<int>(columns, kUnseen));
  std::queue<std::pair<int, int>> frontier;
  for (int row = 0; row < rows; ++row) {
    for (int column = 0; column < columns; ++column) {
      if (grid[row][column] == 'S') {
        distance[row][column] = 0;
        frontier.push({row, column});
      }
    }
  }

  constexpr int kDirections[4][2]{{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  while (!frontier.empty()) {
    auto [row, column] = frontier.front();
    frontier.pop();
    for (const auto& direction : kDirections) {
      const int next_row = row + direction[0];
      const int next_column = column + direction[1];
      if (next_row >= 0 && next_row < rows && next_column >= 0 &&
          next_column < columns && grid[next_row][next_column] != '#' &&
          distance[next_row][next_column] == kUnseen) {
        distance[next_row][next_column] = distance[row][column] + 1;
        frontier.push({next_row, next_column});
      }
    }
  }
  return distance;
}

void PrintDistances(const DistanceGrid& distance) {
  for (const auto& line : distance) {
    for (std::size_t column = 0; column < line.size(); ++column) {
      std::cout << (column == 0 ? "" : " ") << line[column];
    }
    std::cout << '\n';
  }
}

int main() {
  std::vector<std::string> grid{"S.#T", "..#.", "S..T"};
  PrintDistances(MultiSourceDistances(grid));
  grid[1][3] = '#';  // the open cell directly below the upper T
  std::cout << "with a wall at (1,3), the upper T has distance "
            << MultiSourceDistances(grid)[0][3] << '\n';
}
```

Terminal output (`-1` means unseen):

```text
0 1 -1 5
1 2 -1 4
0 1 2 3
with a wall at (1,3), the upper T has distance -1
```

Layer 0 contains both sources. The lower `T` is reached in layer 3 by moving
right along the bottom row. The upper `T` is reached in layer 5, because the
wall column forces the path around through `(2,3)` and `(1,3)`. A wall at
`(1,3)` removes that detour, leaving the upper `T` unseen, so completion would be
impossible rather than a larger number. Seeding both sources before the first pop
makes each cell's distance the nearest-source distance.

</details>

---

### From distances to a completion result

After BFS, scan the required targets:

- if any target still has the unseen distance, the requested completion is
  impossible;
- otherwise, the time when all targets have been reached is the maximum target
  distance;
- if there are no targets, the specification must say whether completion time
  is zero or whether the input is invalid.

The maximum is correct because targets are reached simultaneously over time,
not visited one after another by a single route. Summing their distances would
answer a different question. Counting targets as they are discovered is also
valid, but a final scan often gives a simpler invariant and keeps target
classification independent of queue order.

#### Try it now [Core live] — aggregate the targets (3 minutes)

Using the distance matrix from the previous activity, with targets at `(0,3)`
(distance 5) and `(2,3)` (distance 3), compute the completion time and the
sum of target distances. Which one answers "when are all targets covered?", and
what should be returned when a target is unseen?

<details>
<summary>Reveal solution</summary>

A complete program:

```cpp
#include <algorithm>
#include <cstddef>
#include <iostream>
#include <optional>
#include <queue>
#include <string>
#include <utility>
#include <vector>

constexpr int kUnseen = -1;
using DistanceGrid = std::vector<std::vector<int>>;

// Seeds every 'S' cell at distance zero; '#' is a wall.
DistanceGrid MultiSourceDistances(const std::vector<std::string>& grid) {
  const int rows = static_cast<int>(grid.size());
  const int columns = static_cast<int>(grid.front().size());
  DistanceGrid distance(rows, std::vector<int>(columns, kUnseen));
  std::queue<std::pair<int, int>> frontier;
  for (int row = 0; row < rows; ++row) {
    for (int column = 0; column < columns; ++column) {
      if (grid[row][column] == 'S') {
        distance[row][column] = 0;
        frontier.push({row, column});
      }
    }
  }

  constexpr int kDirections[4][2]{{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  while (!frontier.empty()) {
    auto [row, column] = frontier.front();
    frontier.pop();
    for (const auto& direction : kDirections) {
      const int next_row = row + direction[0];
      const int next_column = column + direction[1];
      if (next_row >= 0 && next_row < rows && next_column >= 0 &&
          next_column < columns && grid[next_row][next_column] != '#' &&
          distance[next_row][next_column] == kUnseen) {
        distance[next_row][next_column] = distance[row][column] + 1;
        frontier.push({next_row, next_column});
      }
    }
  }
  return distance;
}

// The time when every 'T' has been reached, or no value if one never is.
std::optional<int> CompletionTime(const std::vector<std::string>& grid) {
  const DistanceGrid distance = MultiSourceDistances(grid);
  int latest = 0;
  for (std::size_t row = 0; row < grid.size(); ++row) {
    for (std::size_t column = 0; column < grid[row].size(); ++column) {
      if (grid[row][column] != 'T') continue;
      if (distance[row][column] == kUnseen) return std::nullopt;
      latest = std::max(latest, distance[row][column]);
    }
  }
  return latest;
}

int main() {
  std::vector<std::string> grid{"S.#T", "..#.", "S..T"};
  const DistanceGrid distance = MultiSourceDistances(grid);
  std::cout << "completion time = " << *CompletionTime(grid) << '\n';
  std::cout << "sum of target distances = " << distance[0][3] + distance[2][3]
            << '\n';
  grid[1][3] = '#';
  const std::optional<int> blocked = CompletionTime(grid);
  std::cout << "with the extra wall: "
            << (blocked ? std::to_string(*blocked) : "impossible") << '\n';
}
```

Terminal output:

```text
completion time = 5
sum of target distances = 8
with the extra wall: impossible
```

The completion time is the maximum, `5`; the sum, `8`, answers a different
question (total travel by a single agent visiting each). If any target keeps the
unseen sentinel, completion is impossible and the result must be an explicit
failure such as `std::nullopt`, not a large number that can be mistaken for a
time. With no targets, the specification must say whether the result is `0` or
an invalid-input error.

</details>

Multi-source BFS assumes interchangeable sources, unit-time edges, and one
arrival-time objective. Competing agents with different speeds or effects need
additional state or a different shortest-path algorithm; seeding one queue does
not automatically model those rules.

---

### 6. Complexity

With adjacency lists, DFS and BFS both take O(V + E) time and O(V) auxiliary
space. Path reconstruction takes O(L), where `L` is the path length.

On a rectangular grid with constant-degree moves, multi-source BFS takes
O(rows × columns) time and space because each traversable cell is discovered at
most once. Adding more initial sources does not multiply the asymptotic search
cost.

BFS minimizes number of edges only when all edges have equal cost. Weighted
nonnegative graphs require Dijkstra's algorithm; negative edges require other
methods.

#### Try it now [Core live] — estimate the grid cost (2 minutes)

A grid has 1,000 rows and 1,000 columns and 50 simultaneous sources. Give the
asymptotic cost of multi-source BFS and say whether 50 separate BFS runs would
be cheaper.

<details>
<summary>Reveal solution</summary>

One multi-source BFS is O(rows × columns) = O(10^6) time and space, because each
cell enters the queue at most once. Fifty separate runs cost about fifty times as
much and still need an extra pass to take the minimum. This is a complexity
estimate with no output.

</details>

---

### Hour 2 checkpoint

Trace the multi-source implementation by queue layer and verify the final
distance matrix against direct shortest paths on a tiny grid. Explain why the
maximum required-target distance is the completion time and why an unseen target
must produce failure.

#### Try it now [Extension] — verify the BFS against direct paths (8 minutes)

Choose a 3-by-3 grid with two sources and two targets. Compute each cell's
distance by hand from the nearest source, then compare it with the matrix your
BFS produces.

<details>
<summary>Reveal solution</summary>

For example, with sources at the top-left and bottom-right corners of an open
3-by-3 grid, the hand-computed distances are:

```text
0 1 2
1 2 1
2 1 0
```

The center is 2 steps from either corner. A BFS matrix must equal this matrix
cell by cell; any larger value indicates that a source was not seeded or a
neighbor was skipped, and any smaller value indicates that a wall or bound was
ignored. Add a wall and recompute by hand.

With no walls, the hand answer is the Manhattan distance to the nearer corner.
This complete program compares the BFS with it cell by cell:

```cpp
#include <algorithm>
#include <iostream>
#include <queue>
#include <string>
#include <utility>
#include <vector>

constexpr int kUnseen = -1;
using DistanceGrid = std::vector<std::vector<int>>;

// Seeds every 'S' cell at distance zero; '#' is a wall.
DistanceGrid MultiSourceDistances(const std::vector<std::string>& grid) {
  const int rows = static_cast<int>(grid.size());
  const int columns = static_cast<int>(grid.front().size());
  DistanceGrid distance(rows, std::vector<int>(columns, kUnseen));
  std::queue<std::pair<int, int>> frontier;
  for (int row = 0; row < rows; ++row) {
    for (int column = 0; column < columns; ++column) {
      if (grid[row][column] == 'S') {
        distance[row][column] = 0;
        frontier.push({row, column});
      }
    }
  }

  constexpr int kDirections[4][2]{{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  while (!frontier.empty()) {
    auto [row, column] = frontier.front();
    frontier.pop();
    for (const auto& direction : kDirections) {
      const int next_row = row + direction[0];
      const int next_column = column + direction[1];
      if (next_row >= 0 && next_row < rows && next_column >= 0 &&
          next_column < columns && grid[next_row][next_column] != '#' &&
          distance[next_row][next_column] == kUnseen) {
        distance[next_row][next_column] = distance[row][column] + 1;
        frontier.push({next_row, next_column});
      }
    }
  }
  return distance;
}

int main() {
  const std::vector<std::string> grid{"S..", "...", "..S"};
  const DistanceGrid distance = MultiSourceDistances(grid);
  bool matches = true;
  for (int row = 0; row < 3; ++row) {
    for (int column = 0; column < 3; ++column) {
      std::cout << (column == 0 ? "" : " ") << distance[row][column];
      // With no walls, the hand answer is the Manhattan distance to the
      // nearer corner source.
      const int by_hand = std::min(row + column, (2 - row) + (2 - column));
      matches = matches && distance[row][column] == by_hand;
    }
    std::cout << '\n';
  }
  std::cout << (matches ? "matches the hand computation" : "MISMATCH") << '\n';
}
```

Terminal output:

```text
0 1 2
1 2 1
2 1 0
matches the hand computation
```

</details>

---

## Hour 3 — Implicit state graphs and puzzle solving

> **Hour 3 route:** [Puzzles are implicit graphs](#7-puzzles-are-implicit-graphs)
> → [Record actions, not only parents](#record-actions-not-only-parents)
> → [Water Jugs feasibility](#water-jugs-feasibility)
> → [State invariants and duplicate control](#8-state-invariants-and-duplicate-control)
> → [Search is an engineering boundary](#9-search-is-an-engineering-boundary)
> → [Test strategy](#10-test-strategy)
> → [integration studio](#hour-3-integration-studio)

> **Core implementation:** complete one Water Jugs solver with successor,
> goal, BFS, parent/action, and reconstruction boundaries. Other classic puzzles
> and weighted-policy comparisons are optional reading.

### 7. Puzzles are implicit graphs

For water jugs with capacities A and B, one state is the current amount in each
jug:

```cpp
#include <iostream>
#include <set>

struct State {
  int a;
  int b;

  bool operator<(const State& other) const {
    if (a != other.a) {
      return a < other.a;
    }
    return b < other.b;
  }
};

int main() {
  // A std::set keeps its keys in operator< order.
  const std::set<State> states{{2, 0}, {1, 5}, {0, 4}, {1, 3}, {1, 5}};
  for (const State& state : states) {
    std::cout << '(' << state.a << ',' << state.b << ") ";
  }
  std::cout << "\nsize = " << states.size() << '\n';  // duplicate {1,5} ignored
}
```

Output:

```text
(0,4) (1,3) (1,5) (2,0) 
size = 4
```

This comparison orders states first by the amount in jug A and then, when those
amounts are equal, by jug B. `std::map` needs a stable strict ordering to use a
`State` as a key. The explicit two-step comparison reuses Week 11's comparator
contract without introducing tuple utilities in the middle of the solver.

#### Try it now [Core live] — check the key ordering (3 minutes)

Predict the three values printed for `State{1,5} < State{2,0}`,
`State{1,3} < State{1,2}`, and `State{1,2} < State{1,2}`. Why must the last one
be false for a `std::map` key?

<details>
<summary>Reveal solution</summary>

A complete program:

```cpp
#include <iostream>

struct State {
  int a;
  int b;

  bool operator<(const State& other) const {
    if (a != other.a) {
      return a < other.a;
    }
    return b < other.b;
  }
};

int main() {
  std::cout << (State{1, 5} < State{2, 0}) << (State{1, 3} < State{1, 2})
            << (State{1, 2} < State{1, 2}) << '\n';
}
```

Terminal output:

```text
100
```

The first comparison is true because `1 < 2` decides on `a`. The second compares
`b` only because `a` is equal, and `3 < 2` is false. The third is false because
a strict ordering never says that a value is less than itself; if it did,
`std::map` could consider one key both before and after itself, breaking lookups.

</details>

Vertices do not need to be stored in advance. A successor function generates
legal next states:

```cpp
#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

struct State {
  int a;
  int b;

  bool operator<(const State& other) const {
    if (a != other.a) {
      return a < other.a;
    }
    return b < other.b;
  }
};

struct Transition {
  State state;
  std::string action;
};

std::vector<Transition> Successors(State state, int cap_a, int cap_b) {
  if (cap_a < 0 || cap_b < 0 || state.a < 0 || state.a > cap_a || state.b < 0 ||
      state.b > cap_b) {
    throw std::invalid_argument{"invalid jug state or capacity"};
  }

  std::vector<Transition> result{{{cap_a, state.b}, "fill A"},
                                 {{state.a, cap_b}, "fill B"},
                                 {{0, state.b}, "empty A"},
                                 {{state.a, 0}, "empty B"}};

  const int a_to_b = std::min(state.a, cap_b - state.b);
  result.push_back({{state.a - a_to_b, state.b + a_to_b}, "pour A into B"});

  const int b_to_a = std::min(state.b, cap_a - state.a);
  result.push_back({{state.a + b_to_a, state.b - b_to_a}, "pour B into A"});
  return result;
}

int main() {
  for (const Transition& transition : Successors({2, 3}, 3, 5)) {
    std::cout << '(' << transition.state.a << ',' << transition.state.b << ") "
              << transition.action << '\n';
  }
}
```

Output:

```text
(3,3) fill A
(2,5) fill B
(0,3) empty A
(2,0) empty B
(0,5) pour A into B
(3,2) pour B into A
```

From `(2, 3)` all six actions change the state, and every result satisfies
`0 <= a <= 3` and `0 <= b <= 5`.

The full solver combines:

- **state representation:** equality/order/hash and invariant;
- **successor generation:** every legal transition, no illegal transition;
- **goal test:** whether the desired amount is present;
- **search policy:** BFS for fewest moves, DFS for reachability;
- **parent/action record:** explanation of the resulting solution.

This separation also applies to missionaries-and-cannibals, bridge-and-torch,
maze routing, and game AI.

#### Try it now [Core live] — enumerate the successors (5 minutes)

For capacities `(3, 5)` and state `(0, 0)`, list the six transitions that
`Successors` returns, in order. How many distinct states do they produce?

<details>
<summary>Reveal solution</summary>

A complete program:

```cpp
#include <algorithm>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

struct State {
  int a;
  int b;

  bool operator<(const State& other) const {
    if (a != other.a) {
      return a < other.a;
    }
    return b < other.b;
  }
};

struct Transition {
  State state;
  std::string action;
};

std::vector<Transition> Successors(State state, int cap_a, int cap_b) {
  if (cap_a < 0 || cap_b < 0 || state.a < 0 || state.a > cap_a || state.b < 0 ||
      state.b > cap_b) {
    throw std::invalid_argument{"invalid jug state or capacity"};
  }

  std::vector<Transition> result{{{cap_a, state.b}, "fill A"},
                                 {{state.a, cap_b}, "fill B"},
                                 {{0, state.b}, "empty A"},
                                 {{state.a, 0}, "empty B"}};

  const int a_to_b = std::min(state.a, cap_b - state.b);
  result.push_back({{state.a - a_to_b, state.b + a_to_b}, "pour A into B"});

  const int b_to_a = std::min(state.b, cap_a - state.a);
  result.push_back({{state.a + b_to_a, state.b - b_to_a}, "pour B into A"});
  return result;
}

int main() {
  std::set<State> distinct;
  for (const Transition& transition : Successors({0, 0}, 3, 5)) {
    std::cout << '(' << transition.state.a << ',' << transition.state.b << ") "
              << transition.action << '\n';
    distinct.insert(transition.state);
  }
  std::cout << "distinct states = " << distinct.size() << '\n';
}
```

Terminal output:

```text
(3,0) fill A
(0,5) fill B
(0,0) empty A
(0,0) empty B
(0,0) pour A into B
(0,0) pour B into A
distinct states = 3
```

Only three distinct states result: `(3,0)`, `(0,5)`, and the unchanged `(0,0)`.
Four actions return the starting state because emptying an empty jug or
pouring from an empty jug does nothing. The visited map rejects the repeats, and
the invariant `0 <= a <= 3`, `0 <= b <= 5` holds for every result.

</details>

---

### Record actions, not only parents

```cpp
#include <algorithm>
#include <iostream>
#include <map>
#include <optional>
#include <queue>
#include <stdexcept>
#include <string>
#include <vector>

struct State {
  int a;
  int b;

  bool operator<(const State& other) const {
    if (a != other.a) {
      return a < other.a;
    }
    return b < other.b;
  }
};

struct Transition {
  State state;
  std::string action;
};

std::vector<Transition> Successors(State state, int cap_a, int cap_b) {
  if (cap_a < 0 || cap_b < 0 || state.a < 0 || state.a > cap_a || state.b < 0 ||
      state.b > cap_b) {
    throw std::invalid_argument{"invalid jug state or capacity"};
  }

  std::vector<Transition> result{{{cap_a, state.b}, "fill A"},
                                 {{state.a, cap_b}, "fill B"},
                                 {{0, state.b}, "empty A"},
                                 {{state.a, 0}, "empty B"}};

  const int a_to_b = std::min(state.a, cap_b - state.b);
  result.push_back({{state.a - a_to_b, state.b + a_to_b}, "pour A into B"});

  const int b_to_a = std::min(state.b, cap_a - state.a);
  result.push_back({{state.a + b_to_a, state.b - b_to_a}, "pour B into A"});
  return result;
}

struct SolutionStep {
  State state;
  std::string action;
};

struct ParentRecord {
  std::optional<State> parent;
  std::string action;
};

bool IsGoal(State state, int target) {
  return state.a == target || state.b == target;
}

// Follows parent records back from the goal, then reverses them.
std::vector<SolutionStep> ReconstructSteps(
    const std::map<State, ParentRecord>& discovered, State goal) {
  std::vector<SolutionStep> steps;
  std::optional<State> cursor = goal;
  while (cursor) {
    const ParentRecord& record = discovered.at(*cursor);
    steps.push_back({*cursor, record.action});
    cursor = record.parent;  // empty after the start state
  }
  std::reverse(steps.begin(), steps.end());
  return steps;
}

// Returns no value for a valid but unreachable target.
std::optional<std::vector<SolutionStep>> Solve(int cap_a, int cap_b,
                                               int target) {
  if (cap_a <= 0 || cap_b <= 0 || target < 0) {
    throw std::invalid_argument{"invalid capacity or target"};
  }

  const State start{0, 0};
  std::map<State, ParentRecord> discovered{{start, {std::nullopt, "start"}}};
  std::queue<State> frontier;
  frontier.push(start);

  while (!frontier.empty()) {
    const State current = frontier.front();
    frontier.pop();
    if (IsGoal(current, target)) {
      return ReconstructSteps(discovered, current);
    }
    for (const auto& [next, action] : Successors(current, cap_a, cap_b)) {
      if (discovered.count(next) == 0) {  // mark before enqueue
        discovered.emplace(next, ParentRecord{current, action});
        frontier.push(next);
      }
    }
  }
  return std::nullopt;  // every reachable state was processed
}

int main() {
  if (const auto steps = Solve(3, 5, 1)) {
    for (const SolutionStep& step : *steps) {
      std::cout << step.action << " (" << step.state.a << ',' << step.state.b
                << ")\n";
    }
  }
  std::cout << (Solve(4, 6, 5) ? "found" : "no solution for target 5") << '\n';
}
```

Output:

```text
start (0,0)
fill A (3,0)
pour A into B (0,3)
fill A (3,3)
pour A into B (1,5)
no solution for target 5
```

The animation replays that BFS answer: the jug levels change one action at a
time, and the list on the right highlights the current parent-chain step.

![Animated Water Jugs solution for capacities 3 and 5 and target 1: start (0,0), fill A (3,0), pour A into B (0,3), fill A (3,3), pour A into B (1,5)](figures/water_jugs_target1.svg)

`Solve` has the same three boundaries as `ShortestPath`: it rejects malformed
capacities or targets, runs BFS until a goal state leaves the queue, and hands
reconstruction to `ReconstructSteps`. The `discovered.count(next) == 0` test is
the visited check, written the same way as `parent[next] == kUnseen` in Hour 2.

At first discovery, store both the predecessor and the action from that
predecessor. The start state has no parent and uses a label such as `"start"`;
its empty `std::optional` is what ends the reconstruction loop.
Following parents backward and then reversing the collected `SolutionStep`
objects can explain “fill the 5-liter jug” rather than printing only coordinate
pairs. Explainable paths help both demos and successor debugging.

#### Try it now [Core live] — reconstruct an action path (4 minutes)

With capacities `(3, 5)`, BFS from `(0, 0)` to a state where either jug holds `4`
records each state's parent and action. List the six-step explanation after
reversing the parent chain. Why must the chain be reversed?

<details>
<summary>Reveal solution</summary>

A complete program:

```cpp
#include <algorithm>
#include <iostream>
#include <map>
#include <optional>
#include <queue>
#include <stdexcept>
#include <string>
#include <vector>

struct State {
  int a;
  int b;

  bool operator<(const State& other) const {
    if (a != other.a) {
      return a < other.a;
    }
    return b < other.b;
  }
};

struct Transition {
  State state;
  std::string action;
};

std::vector<Transition> Successors(State state, int cap_a, int cap_b) {
  if (cap_a < 0 || cap_b < 0 || state.a < 0 || state.a > cap_a || state.b < 0 ||
      state.b > cap_b) {
    throw std::invalid_argument{"invalid jug state or capacity"};
  }

  std::vector<Transition> result{{{cap_a, state.b}, "fill A"},
                                 {{state.a, cap_b}, "fill B"},
                                 {{0, state.b}, "empty A"},
                                 {{state.a, 0}, "empty B"}};

  const int a_to_b = std::min(state.a, cap_b - state.b);
  result.push_back({{state.a - a_to_b, state.b + a_to_b}, "pour A into B"});

  const int b_to_a = std::min(state.b, cap_a - state.a);
  result.push_back({{state.a + b_to_a, state.b - b_to_a}, "pour B into A"});
  return result;
}

struct SolutionStep {
  State state;
  std::string action;
};

struct ParentRecord {
  std::optional<State> parent;
  std::string action;
};

bool IsGoal(State state, int target) {
  return state.a == target || state.b == target;
}

// Follows parent records back from the goal, then reverses them.
std::vector<SolutionStep> ReconstructSteps(
    const std::map<State, ParentRecord>& discovered, State goal) {
  std::vector<SolutionStep> steps;
  std::optional<State> cursor = goal;
  while (cursor) {
    const ParentRecord& record = discovered.at(*cursor);
    steps.push_back({*cursor, record.action});
    cursor = record.parent;  // empty after the start state
  }
  std::reverse(steps.begin(), steps.end());
  return steps;
}

// Returns no value for a valid but unreachable target.
std::optional<std::vector<SolutionStep>> Solve(int cap_a, int cap_b,
                                               int target) {
  if (cap_a <= 0 || cap_b <= 0 || target < 0) {
    throw std::invalid_argument{"invalid capacity or target"};
  }

  const State start{0, 0};
  std::map<State, ParentRecord> discovered{{start, {std::nullopt, "start"}}};
  std::queue<State> frontier;
  frontier.push(start);

  while (!frontier.empty()) {
    const State current = frontier.front();
    frontier.pop();
    if (IsGoal(current, target)) {
      return ReconstructSteps(discovered, current);
    }
    for (const auto& [next, action] : Successors(current, cap_a, cap_b)) {
      if (discovered.count(next) == 0) {  // mark before enqueue
        discovered.emplace(next, ParentRecord{current, action});
        frontier.push(next);
      }
    }
  }
  return std::nullopt;  // every reachable state was processed
}

int main() {
  if (const auto steps = Solve(3, 5, 4)) {
    for (const SolutionStep& step : *steps) {
      std::cout << step.action << " (" << step.state.a << ',' << step.state.b
                << ")\n";
    }
  }
}
```

Terminal output (each action, then the resulting state):

```text
start (0,0)
fill B (0,5)
pour B into A (3,2)
empty A (0,2)
pour B into A (2,0)
fill B (2,5)
pour B into A (3,4)
```

![Animated Water Jugs solution for capacities 3 and 5 and target 4: start (0,0), fill B (0,5), pour B into A (3,2), empty A (0,2), pour B into A (2,0), fill B (2,5), pour B into A (3,4)](figures/water_jugs_target4.svg)

Walking parents starts at the goal and ends at the start state, so the collected
steps are in reverse; reversing them yields the order a person performs. The
action text is stored at first discovery with the parent, so each line explains a
legal move from the previous state.

</details>

---

### Water Jugs feasibility

> **Supporting mathematical shortcut:** BFS state modeling and duplicate
> control are the required search skills. The gcd condition is a useful early
> rejection rule, not a general requirement for BFS problems.

For positive jug capacities and standard fill/empty/pour actions, a target is
reachable only if it lies in `[0, max(cap_a, cap_b)]` and is divisible by
`gcd(cap_a, cap_b)`. Use this as a fast rejection and a property check against
exhaustive BFS on small capacities. BFS remains necessary when the output
requires a shortest action sequence.

#### Try it now [Core live] — use the divisibility test (3 minutes)

For capacities `(4, 6)`, use `gcd` to decide whether a target of `5` and a target
of `4` are reachable. How does this agree with BFS?

<details>
<summary>Reveal solution</summary>

A complete program:

```cpp
#include <algorithm>
#include <iostream>
#include <map>
#include <numeric>
#include <optional>
#include <queue>
#include <stdexcept>
#include <string>
#include <vector>

struct State {
  int a;
  int b;

  bool operator<(const State& other) const {
    if (a != other.a) {
      return a < other.a;
    }
    return b < other.b;
  }
};

struct Transition {
  State state;
  std::string action;
};

std::vector<Transition> Successors(State state, int cap_a, int cap_b) {
  if (cap_a < 0 || cap_b < 0 || state.a < 0 || state.a > cap_a || state.b < 0 ||
      state.b > cap_b) {
    throw std::invalid_argument{"invalid jug state or capacity"};
  }

  std::vector<Transition> result{{{cap_a, state.b}, "fill A"},
                                 {{state.a, cap_b}, "fill B"},
                                 {{0, state.b}, "empty A"},
                                 {{state.a, 0}, "empty B"}};

  const int a_to_b = std::min(state.a, cap_b - state.b);
  result.push_back({{state.a - a_to_b, state.b + a_to_b}, "pour A into B"});

  const int b_to_a = std::min(state.b, cap_a - state.a);
  result.push_back({{state.a + b_to_a, state.b - b_to_a}, "pour B into A"});
  return result;
}

struct SolutionStep {
  State state;
  std::string action;
};

struct ParentRecord {
  std::optional<State> parent;
  std::string action;
};

bool IsGoal(State state, int target) {
  return state.a == target || state.b == target;
}

// Follows parent records back from the goal, then reverses them.
std::vector<SolutionStep> ReconstructSteps(
    const std::map<State, ParentRecord>& discovered, State goal) {
  std::vector<SolutionStep> steps;
  std::optional<State> cursor = goal;
  while (cursor) {
    const ParentRecord& record = discovered.at(*cursor);
    steps.push_back({*cursor, record.action});
    cursor = record.parent;  // empty after the start state
  }
  std::reverse(steps.begin(), steps.end());
  return steps;
}

// Returns no value for a valid but unreachable target.
std::optional<std::vector<SolutionStep>> Solve(int cap_a, int cap_b,
                                               int target) {
  if (cap_a <= 0 || cap_b <= 0 || target < 0) {
    throw std::invalid_argument{"invalid capacity or target"};
  }

  const State start{0, 0};
  std::map<State, ParentRecord> discovered{{start, {std::nullopt, "start"}}};
  std::queue<State> frontier;
  frontier.push(start);

  while (!frontier.empty()) {
    const State current = frontier.front();
    frontier.pop();
    if (IsGoal(current, target)) {
      return ReconstructSteps(discovered, current);
    }
    for (const auto& [next, action] : Successors(current, cap_a, cap_b)) {
      if (discovered.count(next) == 0) {  // mark before enqueue
        discovered.emplace(next, ParentRecord{current, action});
        frontier.push(next);
      }
    }
  }
  return std::nullopt;  // every reachable state was processed
}

int main() {
  const int cap_a = 4;
  const int cap_b = 6;
  const int divisor = std::gcd(cap_a, cap_b);
  std::cout << "gcd = " << divisor << '\n';
  for (const int target : {5, 4}) {
    const bool by_gcd =
        target <= std::max(cap_a, cap_b) && target % divisor == 0;
    const auto steps = Solve(cap_a, cap_b, target);
    std::cout << "target " << target << ": gcd test "
              << (by_gcd ? "passes" : "fails") << ", BFS ";
    if (steps) {
      std::cout << "moves = " << steps->size() - 1 << '\n';
    } else {
      std::cout << "finds no solution\n";
    }
  }
}
```

Terminal output:

```text
gcd = 2
target 5: gcd test fails, BFS finds no solution
target 4: gcd test passes, BFS moves = 1
```

`std::gcd(4, 6)` is `2`. A target of `5` is not divisible by `2`, so it is
unreachable and BFS would exhaust the reachable states and return no solution. A
target of `4` is in `[0, 6]` and divisible by `2`, and it is reachable in one
move by filling the 4-liter jug. The gcd test rejects impossible targets
quickly; BFS is still needed to find the shortest explanation.

</details>

---

### 8. State invariants and duplicate control

For the jug state:

```text
0 <= a <= cap_a
0 <= b <= cap_b
```

Test successor generation separately and assert the invariant for every result.
Several actions may produce the same state, especially when a jug is already
empty or full. The visited map prevents infinite cycles and unnecessary work.

```cpp
#include <algorithm>
#include <iostream>
#include <map>
#include <optional>
#include <queue>
#include <stdexcept>
#include <string>
#include <vector>

struct State {
  int a;
  int b;

  bool operator<(const State& other) const {
    if (a != other.a) {
      return a < other.a;
    }
    return b < other.b;
  }
};

struct Transition {
  State state;
  std::string action;
};

std::vector<Transition> Successors(State state, int cap_a, int cap_b) {
  if (cap_a < 0 || cap_b < 0 || state.a < 0 || state.a > cap_a || state.b < 0 ||
      state.b > cap_b) {
    throw std::invalid_argument{"invalid jug state or capacity"};
  }

  std::vector<Transition> result{{{cap_a, state.b}, "fill A"},
                                 {{state.a, cap_b}, "fill B"},
                                 {{0, state.b}, "empty A"},
                                 {{state.a, 0}, "empty B"}};

  const int a_to_b = std::min(state.a, cap_b - state.b);
  result.push_back({{state.a - a_to_b, state.b + a_to_b}, "pour A into B"});

  const int b_to_a = std::min(state.b, cap_a - state.a);
  result.push_back({{state.a + b_to_a, state.b - b_to_a}, "pour B into A"});
  return result;
}

struct ParentRecord {
  std::optional<State> parent;
  std::string action;
};

bool IsValid(State state, int cap_a, int cap_b) {
  return 0 <= state.a && state.a <= cap_a && 0 <= state.b && state.b <= cap_b;
}

int main() {
  const int cap_a = 3;
  const int cap_b = 5;
  std::map<State, ParentRecord> discovered;  // visited set + parent + action
  std::queue<State> frontier;
  discovered.emplace(State{0, 0}, ParentRecord{std::nullopt, "start"});
  frontier.push({0, 0});
  int generated = 0;
  int repeated = 0;
  while (!frontier.empty()) {
    const State current = frontier.front();
    frontier.pop();
    for (const Transition& transition : Successors(current, cap_a, cap_b)) {
      ++generated;
      if (!IsValid(transition.state, cap_a, cap_b)) {
        std::cout << "invariant broken by " << transition.action << '\n';
        return 1;
      }
      if (discovered
              .emplace(transition.state,
                       ParentRecord{current, transition.action})
              .second) {
        frontier.push(transition.state);
      } else {
        ++repeated;
      }
    }
  }
  std::cout << "reachable states = " << discovered.size()
            << ", successors generated = " << generated
            << ", rejected as repeats = " << repeated << '\n';
}
```

Output:

```text
reachable states = 16, successors generated = 96, rejected as repeats = 81
```

Only 15 of the 96 generated successors are new states; the other 81 are
repeats that the map rejects. Together with the start state, which is
discovered before the loop, that gives 16 reachable states.
Every generated state passed the invariant check.

The `discovered` map from the previous section is also the visited set: a state
is seen exactly when it has an entry. A plain `std::map<State, State>` of
parents would serve the same role when the explanation text is not needed.

For larger state spaces, `unordered_map` can improve average lookup if `State`
has a correct equality operation and hash function.

---

### 9. Search is an engineering boundary

Keep I/O and visualization outside the solver. A solver that receives a model
and returns `optional<vector<SolutionStep>>` can be unit-tested without a
terminal or game window. Reserve absence for a valid but unreachable target;
reject malformed capacities or states at the contract boundary. The final
project should isolate non-graphical game logic in the same way.

AI-generated search code often looks plausible while it:

- marks visited too late;
- omits one legal successor;
- admits an illegal state;
- reconstructs parents in the wrong direction;
- assumes BFS handles weighted costs;
- captures a reference that later dangles.

Use tiny hand-drawn state graphs and properties to audit generated code.

#### Try it now [Core live] — audit generated search code (4 minutes)

Generated code for the shortest path pops a vertex, then marks it visited, then
pushes unmarked neighbors. It stores `parent[start] = -1`, rebuilds the path
from `start` forward, and uses the same queue for weighted edges. Name the four
defects and the failing hand-drawn test for the first one.

<details>
<summary>Reveal solution</summary>

1. Marking at pop allows duplicates: on the example graph `E` is enqueued from
   both `B` and `C` (mark at discovery instead).
2. `parent[start] = -1` makes reconstruction need a special case and can look like
   the unseen sentinel; set the start's parent to itself or use a separate flag.
3. Rebuilding forward is wrong: parents point backward, so walk from `goal` and
   reverse.
4. A FIFO queue does not minimize weighted cost; use Dijkstra for weights.

The first defect shows up as `E` appearing twice in the queue on the hand-drawn
six-vertex graph; the program in the Hour 2 marking-time activity prints exactly
that queue. The other three items are a code review with no program output.

</details>

---

### 10. Test strategy

- start equals goal;
- goal unreachable;
- no sources, one source, and several simultaneous sources;
- every required grid cell reachable versus at least one isolated target;
- a target equally near two sources and a map with no targets;
- one-edge solution;
- graph with a cycle;
- multiple shortest paths;
- invalid vertex input;
- puzzle successors at empty, full, and partially filled boundaries;
- returned path begins at start, ends at goal, and every adjacent pair is legal.

For BFS, verify not only that a path works but that no shorter path exists on
small exhaustively enumerable cases.

#### Try it now [Extension] — turn the checklist into cases (5 minutes)

Write one concrete input and expected result for “start equals goal”, “goal
unreachable”, and “graph with a cycle” on a graph of your choice.

<details>
<summary>Reveal solution</summary>

- Start equals goal: the path is `[start]` with zero edges, not absent.
- Goal unreachable: two disconnected vertices give `std::nullopt`.
- Cycle: the triangle `0-1-2-0` from `0` to `2` returns the one-edge path
  `[0, 2]`, and the traversal terminates because of the visited set.

For each case, state the expected result before running the implementation.
This complete program checks all three:

```cpp
#include <algorithm>
#include <cstddef>
#include <iostream>
#include <optional>
#include <queue>
#include <stdexcept>
#include <string>
#include <vector>

using Graph = std::vector<std::vector<int>>;

constexpr int kUnseen = -1;  // parent of a vertex not yet discovered

void CheckVertex(const Graph& graph, int vertex) {
  if (vertex < 0 || static_cast<std::size_t>(vertex) >= graph.size()) {
    throw std::out_of_range{"vertex outside graph"};
  }
}

// Walks parent links back from goal to start, then reverses the result.
std::vector<int> ReconstructPath(const std::vector<int>& parent, int start,
                                 int goal) {
  std::vector<int> path{goal};
  while (path.back() != start) {
    path.push_back(parent.at(path.back()));
  }
  std::reverse(path.begin(), path.end());
  return path;
}

std::optional<std::vector<int>> ShortestPath(const Graph& graph, int start,
                                             int goal) {
  CheckVertex(graph, start);
  CheckVertex(graph, goal);

  std::vector<int> parent(graph.size(), kUnseen);
  std::queue<int> frontier;
  parent.at(start) = start;  // discovered, with no predecessor
  frontier.push(start);

  while (!frontier.empty()) {
    const int current = frontier.front();
    frontier.pop();
    if (current == goal) {
      return ReconstructPath(parent, start, goal);
    }
    for (const int next : graph.at(current)) {
      if (parent.at(next) == kUnseen) {
        parent.at(next) = current;  // mark before enqueue
        frontier.push(next);
      }
    }
  }
  return std::nullopt;  // every reachable vertex was processed
}

void Report(const std::string& name, const Graph& graph, int start, int goal) {
  std::cout << name << ':';
  if (const auto path = ShortestPath(graph, start, goal)) {
    for (const int vertex : *path) {
      std::cout << ' ' << vertex;
    }
  } else {
    std::cout << " no path";
  }
  std::cout << '\n';
}

int main() {
  Report("start equals goal", Graph{{1}, {0}}, 0, 0);
  Report("goal unreachable", Graph{{}, {}}, 0, 1);
  Report("triangle 0 to 2", Graph{{1, 2}, {0, 2}, {0, 1}}, 0, 2);
}
```

Terminal output:

```text
start equals goal: 0
goal unreachable: no path
triangle 0 to 2: 0 2
```

</details>

---

### Hour 3 integration studio

Implement Water Jugs with `State`, `Successors`, `goal`, BFS, parent/action
records, and formatted output. Assert invariants for every successor. Compare
with hand solutions and exhaustive small cases.

#### Try it now [Extension] — assemble the solver (10 minutes)

Assemble `State`, `Successors`, the goal test, BFS, the parent/action map, and a
formatter. Use the capacities and goal from the action-path activity as the first
test.

<details>
<summary>Reveal solution</summary>

The boundaries are separate functions: `Successors(state, cap_a, cap_b)` returns
transitions; `IsGoal(state, target)` tests either jug; and
`Solve(cap_a, cap_b, target)` returns
`std::optional<std::vector<SolutionStep>>` using a FIFO queue and a
`std::map<State, ParentRecord>` that is updated at first discovery. A
`PrintSolution` function formats each step. For `(3, 5)` and target `4`, the
result has seven entries including `start` and ends in `(3,4)`; a test that
asserts the invariant for every successor and that consecutive states are
connected by a legal action covers the contract. Reject a negative capacity at
the boundary; return no value for an unreachable target such as `(4, 6)` with
target `5`. The solver prints nothing; only the formatter does.

A complete program:

```cpp
#include <algorithm>
#include <cstddef>
#include <iostream>
#include <map>
#include <optional>
#include <queue>
#include <stdexcept>
#include <string>
#include <vector>

struct State {
  int a;
  int b;

  bool operator<(const State& other) const {
    if (a != other.a) {
      return a < other.a;
    }
    return b < other.b;
  }
};

struct Transition {
  State state;
  std::string action;
};

std::vector<Transition> Successors(State state, int cap_a, int cap_b) {
  if (cap_a < 0 || cap_b < 0 || state.a < 0 || state.a > cap_a || state.b < 0 ||
      state.b > cap_b) {
    throw std::invalid_argument{"invalid jug state or capacity"};
  }

  std::vector<Transition> result{{{cap_a, state.b}, "fill A"},
                                 {{state.a, cap_b}, "fill B"},
                                 {{0, state.b}, "empty A"},
                                 {{state.a, 0}, "empty B"}};

  const int a_to_b = std::min(state.a, cap_b - state.b);
  result.push_back({{state.a - a_to_b, state.b + a_to_b}, "pour A into B"});

  const int b_to_a = std::min(state.b, cap_a - state.a);
  result.push_back({{state.a + b_to_a, state.b - b_to_a}, "pour B into A"});
  return result;
}

struct SolutionStep {
  State state;
  std::string action;
};

struct ParentRecord {
  std::optional<State> parent;
  std::string action;
};

bool IsGoal(State state, int target) {
  return state.a == target || state.b == target;
}

// Follows parent records back from the goal, then reverses them.
std::vector<SolutionStep> ReconstructSteps(
    const std::map<State, ParentRecord>& discovered, State goal) {
  std::vector<SolutionStep> steps;
  std::optional<State> cursor = goal;
  while (cursor) {
    const ParentRecord& record = discovered.at(*cursor);
    steps.push_back({*cursor, record.action});
    cursor = record.parent;  // empty after the start state
  }
  std::reverse(steps.begin(), steps.end());
  return steps;
}

// Returns no value for a valid but unreachable target.
std::optional<std::vector<SolutionStep>> Solve(int cap_a, int cap_b,
                                               int target) {
  if (cap_a <= 0 || cap_b <= 0 || target < 0) {
    throw std::invalid_argument{"invalid capacity or target"};
  }

  const State start{0, 0};
  std::map<State, ParentRecord> discovered{{start, {std::nullopt, "start"}}};
  std::queue<State> frontier;
  frontier.push(start);

  while (!frontier.empty()) {
    const State current = frontier.front();
    frontier.pop();
    if (IsGoal(current, target)) {
      return ReconstructSteps(discovered, current);
    }
    for (const auto& [next, action] : Successors(current, cap_a, cap_b)) {
      if (discovered.count(next) == 0) {  // mark before enqueue
        discovered.emplace(next, ParentRecord{current, action});
        frontier.push(next);
      }
    }
  }
  return std::nullopt;  // every reachable state was processed
}

// Only the formatter prints; Solve returns data.
void PrintSolution(const std::vector<SolutionStep>& steps) {
  for (const SolutionStep& step : steps) {
    std::cout << step.action << " (" << step.state.a << ',' << step.state.b
              << ")\n";
  }
}

// Every consecutive pair must be connected by the recorded legal action.
bool IsLegalPath(const std::vector<SolutionStep>& steps, int cap_a, int cap_b) {
  for (std::size_t i = 1; i < steps.size(); ++i) {
    bool found = false;
    for (const Transition& transition :
         Successors(steps[i - 1].state, cap_a, cap_b)) {
      found = found || (transition.action == steps[i].action &&
                        transition.state.a == steps[i].state.a &&
                        transition.state.b == steps[i].state.b);
    }
    if (!found) return false;
  }
  return true;
}

int main() {
  const auto steps = Solve(3, 5, 4);
  PrintSolution(*steps);
  std::cout << "entries = " << steps->size()
            << ", legal path = " << std::boolalpha << IsLegalPath(*steps, 3, 5)
            << '\n';
  std::cout << "(4, 6) target 5: " << (Solve(4, 6, 5) ? "found" : "no solution")
            << '\n';
  try {
    (void)Solve(-3, 5, 4);
  } catch (const std::invalid_argument& error) {
    std::cout << "negative capacity: rejected (" << error.what() << ")\n";
  }
}
```

Terminal output:

```text
start (0,0)
fill B (0,5)
pour B into A (3,2)
empty A (0,2)
pour B into A (2,0)
fill B (2,5)
pour B into A (3,4)
entries = 7, legal path = true
(4, 6) target 5: no solution
negative capacity: rejected (invalid capacity or target)
```

</details>

---

## Final project handoff — Test logic without the window

Choose an approved project behavior with a clean state transition: an enemy
mode, cooldown, targeting rule, wave state, or pathfinding policy. Represent its
inputs and outputs without Allegro handles so normal, boundary, and impossible
states can be tested deterministically. The graphical layer should translate
events into model inputs and render resulting state; it should not contain the
only copy of the rule.

For AI-assisted algorithms, require tiny counterexamples and properties in
addition to example outputs. A path must use legal adjacent states; an FSM must
define every relevant state/event pair; a target selector must state its tie
rule. Thursday's deliverable combines automated logic tests with a repeatable
manual integration plan.

#### Try it now [Extension] — separate a rule from the window (6 minutes)

Pick a cooldown or targeting rule from the project and define its model inputs
and outputs without graphics types, then list three normal, boundary, and
impossible test cases.

<details>
<summary>Reveal solution</summary>

For example, a tower cooldown can be modeled as `Cooldown{remaining}` with
`Update(seconds)` and `TryFire()` that returns whether firing is allowed. Normal:
after `Update(1.0)` with remaining `0.5`, `TryFire()` is true. Boundary: remaining
exactly `0` allows firing; `Update(0)` leaves the state unchanged. Impossible:
negative seconds or a negative initial cooldown is rejected at the boundary. The
graphics code only forwards frame time and displays the result.

A complete program:

```cpp
#include <algorithm>
#include <iostream>
#include <stdexcept>

// Model only: no window, timer, or graphics type appears here.
class Cooldown {
 public:
  explicit Cooldown(double remaining) : remaining_{remaining} {
    if (remaining < 0) throw std::invalid_argument{"negative cooldown"};
  }

  void Update(double seconds) {
    if (seconds < 0) throw std::invalid_argument{"negative seconds"};
    remaining_ = std::max(0.0, remaining_ - seconds);
  }

  // Reports whether firing is allowed now.
  bool TryFire() const {
    return remaining_ == 0.0;
  }
  double Remaining() const {
    return remaining_;
  }

 private:
  double remaining_;
};

int main() {
  std::cout << std::boolalpha;

  Cooldown normal{0.5};
  normal.Update(1.0);
  std::cout << "normal: " << normal.TryFire() << '\n';

  Cooldown ready{0.0};
  Cooldown waiting{0.5};
  waiting.Update(0.0);
  std::cout << "boundary: " << ready.TryFire() << ", Update(0) keeps "
            << waiting.Remaining() << '\n';

  try {
    waiting.Update(-1.0);
  } catch (const std::invalid_argument& error) {
    std::cout << "impossible: " << error.what() << " rejected\n";
  }
  try {
    Cooldown broken{-1.0};
  } catch (const std::invalid_argument& error) {
    std::cout << "impossible: " << error.what() << " rejected\n";
  }
}
```

Terminal output:

```text
normal: true
boundary: true, Update(0) keeps 0.5
impossible: negative seconds rejected
impossible: negative cooldown rejected
```

</details>

---

## Check yourself

1. Why does a graph traversal need visited state while a tree traversal may not?
2. Why can an implicit geometric DFS take O(V²) even though each vertex is
   marked only once?
3. Why must coordinate arithmetic be widened before subtraction and squaring?
4. Prove briefly that BFS discovers vertices in distance order.
5. Why is a parent map also a visited set in the example?
6. Why does seeding a queue with every source compute distance to the nearest
   source rather than the first source listed?
7. When is the maximum target distance the correct aggregate, and what does an
   unseen target mean?
8. List all successors of jug state `(0, 0)` for capacities `(3, 5)`.
9. Change the search objective from fewest moves to least total pouring cost.

<details>
<summary>Reveal solutions</summary>

1. A general graph may contain cycles, so a traversal can return to a vertex it
   already processed; a tree has exactly one path to each node.
2. Each vertex is marked once, but each visited vertex may test all V candidates
   with the proximity predicate, giving O(V²) checks.
3. Subtraction and multiplication happen in the operand type, so converting after
   an overflowing operation is too late.
4. By induction on distance: the queue holds layer `d` before layer `d+1`, and
   each newly discovered vertex is one edge farther than its parent, so a vertex
   is first found in its smallest layer.
5. A vertex has a parent exactly when it has been discovered, so a parent entry
   doubles as the visited flag.
6. All sources start at distance zero, so a vertex's first discovery comes from
   whichever source is nearest, not from the first one listed.
7. The maximum is correct when targets are covered simultaneously; an unseen
   target means completion is impossible and must be reported explicitly.
8. `(3,0) fill A`, `(0,5) fill B`, and four actions that return `(0,0)`
   (`empty A`, `empty B`, and both pours); three distinct states.
9. Use a priority queue (Dijkstra) because ordinary BFS assumes every action has
   the same cost.

Items 1–9 are explanations and produce no terminal output.

</details>

---

## Summary

- Adjacency lists represent sparse explicit graphs efficiently.
- DFS explores depth; BFS gives shortest paths in unweighted graphs.
- Multi-source BFS models simultaneous unit-cost propagation and computes each
  reachable vertex's distance from its nearest source.
- A completion-time query takes the maximum required-target distance and must
  report unreachable targets explicitly.
- A neighbor predicate can define an implicit geometric graph, but its cost
  depends on how candidates are generated.
- An outer visited sweep partitions an undirected graph into connected
  components; component size supports later classification.
- Parent links turn reachability into an explainable path.
- State-space search treats puzzles as implicit graphs.
- Clean separation of model, successors, goal, and policy makes search testable.

---

## Optional enrichment

These comparisons support further problem solving but are not part of the three
live implementations in the core lecture.

### Representation choices and iterative DFS

| Representation | Storage | Edge query | Neighbor iteration |
|----------------|---------|------------|--------------------|
| Edge list | O(E) | O(E) | O(E) scan |
| Matrix | O(V²) | O(1) | O(V) per vertex |
| Adjacency list | O(V+E) | O(degree) typically | O(degree) |

An iterative DFS uses `std::stack<int>` instead of call frames. Mark a vertex at
discovery or deliberately tolerate duplicate stack entries, and document whether
neighbor insertion order matters to tests. For proximity graphs, compare an
O(V²) matrix, materialized lists, an on-demand predicate, and spatial buckets;
do not claim O(V+E) unless neighbor generation actually enumerates only edges.

---

### Search-policy comparison

- BFS: FIFO queue and unit edge cost.
- DFS: stack/recursion for reachability or exhaustive exploration.
- Dijkstra: priority queue and nonnegative weighted cost.
- A*: priority queue plus an admissible heuristic toward a goal.

Construct a weighted graph where BFS uses fewer edges but higher total cost.
Changing the worklist alone is insufficient if visited/finalization logic still
assumes BFS.

#### Try it now [Extension] — find a counterexample for BFS (5 minutes)

Construct a graph with a direct edge `A-C` of cost 10 and a two-edge route
`A-B-C` with costs 1 and 1. What does BFS return, and what is the true cheapest
path?

<details>
<summary>Reveal solution</summary>

BFS returns the one-edge path `A-C` because it minimizes edge count, but its cost
is 10. The cheapest path is `A-B-C` with cost 2. Dijkstra's priority queue
finalizes a vertex only when no cheaper route can arrive, so it chooses `A-B-C`.
Marking vertices at first discovery, which is correct for BFS, would also fix the
cost too early here.

A complete program:

```cpp
#include <functional>
#include <iostream>
#include <queue>
#include <utility>
#include <vector>

// graph[u] lists (v, cost); A=0, B=1, C=2, undirected.
using WeightedGraph = std::vector<std::vector<std::pair<int, int>>>;

int PathCost(const WeightedGraph& graph, const std::vector<int>& parent,
             int goal) {
  int cost = 0;
  for (int vertex = goal; parent[vertex] != vertex; vertex = parent[vertex]) {
    for (const auto& [neighbor, weight] : graph[parent[vertex]]) {
      if (neighbor == vertex) cost += weight;
    }
  }
  return cost;
}

void PrintPath(const char* name, const WeightedGraph& graph,
               const std::vector<int>& parent, int goal) {
  std::vector<char> reversed;
  for (int vertex = goal;; vertex = parent[vertex]) {
    reversed.push_back(static_cast<char>('A' + vertex));
    if (parent[vertex] == vertex) break;
  }
  std::cout << name << ':';
  for (auto it = reversed.rbegin(); it != reversed.rend(); ++it) {
    std::cout << ' ' << *it;
  }
  std::cout << " (cost " << PathCost(graph, parent, goal) << ")\n";
}

int main() {
  const WeightedGraph graph{
      {{1, 1}, {2, 10}}, {{0, 1}, {2, 1}}, {{0, 10}, {1, 1}}};

  // BFS ignores the weights and marks at discovery.
  std::vector<int> bfs_parent(graph.size(), -1);
  std::queue<int> frontier;
  bfs_parent[0] = 0;
  frontier.push(0);
  while (!frontier.empty()) {
    const int current = frontier.front();
    frontier.pop();
    for (const auto& [neighbor, weight] : graph[current]) {
      (void)weight;
      if (bfs_parent[neighbor] == -1) {
        bfs_parent[neighbor] = current;
        frontier.push(neighbor);
      }
    }
  }
  PrintPath("BFS", graph, bfs_parent, 2);

  // Dijkstra: a cost may still improve until the vertex is popped.
  std::vector<int> best(graph.size(), -1);
  std::vector<int> parent(graph.size(), -1);
  using Entry = std::pair<int, int>;  // (cost, vertex)
  std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> queue;
  best[0] = 0;
  parent[0] = 0;
  queue.push({0, 0});
  while (!queue.empty()) {
    const auto [cost, vertex] = queue.top();
    queue.pop();
    if (cost != best[vertex]) continue;  // stale entry
    for (const auto& [neighbor, weight] : graph[vertex]) {
      if (best[neighbor] == -1 || cost + weight < best[neighbor]) {
        best[neighbor] = cost + weight;
        parent[neighbor] = vertex;
        queue.push({best[neighbor], neighbor});
      }
    }
  }
  PrintPath("Dijkstra", graph, parent, 2);
}
```

Terminal output:

```text
BFS: A C (cost 10)
Dijkstra: A B C (cost 2)
```

</details>

---

### Additional classic state spaces

| Puzzle | State | Critical invariant | Typical action |
|--------|-------|--------------------|----------------|
| Water Jugs | `(amount_a, amount_b)` | capacities respected | fill, empty, pour |
| Missionaries/Cannibals | counts on each side + boat side | missionaries safe on both sides | move one/two people |
| Bridge and Torch | side-set + torch side | torch travels with movers | one/two cross |
| Maze | cell position | open and in bounds | move to neighbor |

Bridge and Torch has weighted actions, so shortest move count and minimum time
are different objectives. Elapsed time is the path cost, not part of the state:
putting it in the state would make the same arrangement of people look like
many different vertices. The Week 15 lecture notes solve it with Dijkstra's
algorithm. As a final extension, change Water Jugs from fewest
moves to least total poured volume and explain why ordinary BFS is insufficient.

---

## References and source materials

- [Finding paths](<https://github.com/htchen/i2p-nthu/blob/master/程式設計二/week%2013%20找路徑/week%2013%20找路徑.md>)
- [Water Jugs Problem](<https://github.com/htchen/i2p-nthu/blob/master/程式設計二/week%2014%20Water%20Jugs%20Problem/Water%20Jugs%20Problem%20（倒水問題）.md>)
- [Missionary and Torch](<https://github.com/htchen/i2p-nthu/blob/master/程式設計二/week%2016%20Missionary%20and%20Torch/week%2016%20Missionary%20and%20Torch.md>)
- [2025 Week 11 notebook (Colab)](https://colab.research.google.com/drive/1RjtHSu-82v1dQt-p2teRmKwjV9bLlQsK)
- [2025 Week 12 notebook (Colab)](https://colab.research.google.com/drive/1ptTly6n8Aplezu-3jUSrFZkeSW7UOdq4)
- [2025 Week 13 notebook (Colab)](https://colab.research.google.com/drive/1193hkL5wgE4RY4zmSHNLs4XXay0gktfM)
