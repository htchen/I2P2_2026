# Python Contrast Companion for Week 15

Read this companion beside the [Week 15 lecture notes](week15_lecture.md).
Dijkstra's algorithm, state encoding, and run-length encoding transfer
directly to Python. Structured bindings, variant visitors, fold expressions,
ranges, concepts, and formatters have close Python relatives, but Python checks
most of those contracts at run time rather than at compile time. The runnable
[`python_examples.py`](python_examples.py) tests every translation below that
has Python code.

## Relationship labels

- **Direct algorithm:** the state, invariant, and complexity transfer closely.
- **Closest Python model:** the design intent survives, but a C++ compile-time
  guarantee becomes a run-time check or a convention.
- **No faithful translation:** the C++ mechanism controls copying, threads, or
  binary layout in a way Python code does not express.

## Coverage map

Every fenced example in the Week 15 note is accounted for below.

| Source example | Relationship | Companion treatment |
|---|---|---|
| `RiverState`, `BankIsSafe`, `IsLegal`, the crossing-count BFS, and the path-recording Extension | Direct algorithm | Frozen ordered dataclass, the same two-bank check, `solve_river` records parents, and `crossing_loads` derives each load |
| Bridge and Torch plans table | Direct algorithm | Same arithmetic; `min_crossing_time` returns 17 |
| Dijkstra loop with `priority_queue` | Direct algorithm | `heapq` is already a min-heap; stale entries are skipped the same way |
| Weighted trace-graph diagram and priority-queue trace | Direct algorithm | `shortest_cost` returns 6 on the same edges |
| `TorchState` bitmask encoding and key printout | Direct algorithm | Python integers hold the same bits; `0b0011 \| 1 << 4 == 19` |
| `Divide`, map-loop bindings, and the copy/reference trace | Closest Python model | Tuple unpacking and `dict.items()` bind names to the same objects; there is no copy-or-reference choice |
| `if` with an initializer | Closest Python model | The walrus operator `:=`, but its name outlives the `if` |
| `Event` variant with `index`, `get`, `get_if`, the `Overloaded` visitor, and the hand-written `DescribeVisitor` | Closest Python model | Dataclasses plus `isinstance` or `match`; a missing case is found only at run time |
| Fold expressions | Closest Python model | `all()`, `sum()`, and `functools.reduce` over a tuple of arguments |
| `accumulate`, `reduce`, `transform_reduce` | Closest Python model | `functools.reduce` is left-to-right like `accumulate`; `sum` with a generator is a dot product |
| Run-length encoding | Direct algorithm | `itertools.groupby` |
| Ranges pipelines | Closest Python model | Generators, `filter`, and `itertools.islice` are lazy in the same way |
| `Addable` concept | Closest Python model | `typing.Protocol` documents the requirement; only a type checker enforces it |
| `std::format` calls and `std::formatter<Point>` | Closest Python model | f-strings use the same `{:>6.2f}` specifiers; `__format__` receives the specifier text |
| C++23 preview program | Closest Python model | Python functions can always recurse by name; `zip` and `enumerate` are built in |
| pybind11 module and build command | No faithful translation | Explained below; the Python side is ordinary function calls |
| OpenMP reduction | No faithful translation | Explained below; CPython threads do not run Python bytecode in parallel |

## Dijkstra with `heapq`

`heapq` keeps the smallest item at index 0, so no `std::greater` is needed.
Tuples compare element by element, so `(cost, vertex)` orders by cost first,
exactly like `std::pair`.

```python
def shortest_cost(graph, start, goal):
    best = {start: 0}
    frontier = [(0, start)]
    while frontier:
        cost, vertex = heapq.heappop(frontier)
        if cost != best[vertex]:
            continue  # stale entry
        if vertex == goal:
            return cost
        for neighbor, weight in graph[vertex]:
            candidate = cost + weight
            if neighbor not in best or candidate < best[neighbor]:
                best[neighbor] = candidate
                heapq.heappush(frontier, (candidate, neighbor))
    return None
```

`heapq` has no decrease-key operation either, so lazy deletion carries over
unchanged. Returning `None` plays the role of the starter's empty
`std::optional<int>`.

The snippet omits input validation. `python_examples.py` checks every edge
before the loop, as the C++ starter requires. Checking each edge only while
expanding a vertex is not enough: the search returns when the goal is popped,
so an edge it never expands could still be negative. Python also needs an
explicit range check, because `graph[-1]` silently means the last vertex
instead of raising an error.

## Unpacking is binding, not copying

C++ chooses between `auto [x, y]` (copy) and `auto& [x, y]` (reference).
Python unpacking always binds new names to the *same* objects:

```python
values = [1, 2]
x, y = values
x = 10          # rebinds x; the list is unchanged
```

Rebinding a name never changes the list, and integers are immutable, so the
C++ output `20 2 10 2` has no direct Python equivalent. To change an element,
assign through the container: `values[0] = 20`.

The walrus operator resembles an `if` initializer:

```python
if (found := scores.get("Bob")) is not None:
    print(found)
```

Unlike the C++17 form, `found` remains visible after the `if` statement;
`python_examples.py` asserts that it still holds `81`.

## Variant visitors and `match`

A closed set of event types maps to dataclasses and a structural `match`:

```python
def describe(event: Event) -> str:
    match event:
        case KeyPress(key=key):
            return f"key {key}"
        case MouseClick(x=x, y=y):
            return f"click ({x},{y})"
        case Tick(seconds=seconds):
            return f"tick {int(seconds * 1000)} ms"
    raise TypeError(f"unhandled event {event!r}")
```

Adding a `Quit` class does not stop the program from starting. The final
`raise` is the run-time replacement for the C++ compile-time error. A static
type checker can report the missing case if the union is annotated, but the
interpreter does not.

## Folds and reductions

| C++ | Python |
|---|---|
| `(... && args)` | `all(args)`; `all(())` is `True` |
| `(0 + ... + args)` | `sum(args)`; `sum(())` is `0` |
| `std::accumulate(..., 0, std::minus<>{})` | `functools.reduce(operator.sub, values, 0)` gives `-6` |
| `std::transform_reduce(x, y, 0.0)` | `sum(a * b for a, b in zip(x, y))` gives `32.0` |

`functools.reduce` is strictly left to right, like `accumulate`. Python has no
built-in equivalent of the reordering permission that `std::reduce` grants.

## Lazy pipelines and protocols

Generators and iterator tools are lazy, so this stops after five primes even
though `itertools.count` is infinite:

```python
primes = filter(is_prime, itertools.count(1_000_000))
first_five = list(itertools.islice(primes, 5))
```

Like a C++ view, a generator refers to its source. Unlike a view over a
vector, which can be iterated again, a generator can be consumed only once.

A `typing.Protocol` describes the same requirement as the `Addable` concept:

```python
class SupportsAdd(Protocol):
    def __add__(self, other: SupportsAdd) -> SupportsAdd: ...
```

The interpreter ignores it; only a static type checker such as mypy reports a
type that lacks `__add__`. In `python_examples.py`, `total([object()],
object())` starts running and raises `TypeError` at the first `+`. C++ rejects
the call during compilation.

## `__format__` and `std::formatter`

Python passes the text after `:` to `__format__`, just as C++ passes it to
`parse`:

```python
def __format__(self, spec: str) -> str:
    if spec:
        raise ValueError(f"unknown Money format {spec!r}")
    sign = "-" if self.cents < 0 else ""
    return f"{sign}${abs(self.cents) // 100}.{abs(self.cents) % 100:02}"
```

An unknown specifier raises at run time, while the C++ version is rejected when
the format string is a literal.

## Where there is no faithful translation

- **pybind11:** the C++ side defines functions and the Python side simply calls
  them. The lecture's copying questions only arise at the C++ boundary: a
  Python list is converted into a new `std::vector`. Pure Python code never
  makes that choice.
- **OpenMP:** `#pragma omp parallel for reduction` runs C++ loop iterations on
  several threads with private partial sums. In the default CPython build,
  threads do not execute Python bytecode in parallel, so the speedup comes
  from libraries such as NumPy or from separate processes, each with its own
  memory. A data race on a shared C++ integer is undefined behavior; Python's
  equivalent risk is a lost update between threads, which is a logic error
  rather than undefined behavior.

## What should transfer back to C++

- Write the state, successors, goal test, and cost model before choosing BFS or
  Dijkstra.
- Treat a missing `match` case as a reason to prefer `std::variant`, where the
  compiler finds it.
- Prefer the binary fold or an explicit initial value whenever an empty input
  is possible.
- Remember that generators and most views refer to data they do not own.

Runnable versions are collected in
[`python_examples.py`](python_examples.py). Run them with:

```sh
python3 week15/lectures/python_examples.py
```
