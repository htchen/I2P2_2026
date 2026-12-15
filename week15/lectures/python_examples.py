"""Runnable Python contrasts for the Week 15 examples."""

from __future__ import annotations

import functools
import heapq
import itertools
import operator
from collections import deque
from dataclasses import dataclass
from typing import Iterator, Optional, Protocol, Union


# --- Hour 1: unweighted and weighted state search ---------------------------


@dataclass(frozen=True, order=True)
class RiverState:
    missionaries_left: int
    cannibals_left: int
    boat_left: bool


def bank_is_safe(missionaries: int, cannibals: int) -> bool:
    return missionaries == 0 or missionaries >= cannibals


def is_legal(state: RiverState, missionaries: int, cannibals: int) -> bool:
    m, c = state.missionaries_left, state.cannibals_left
    return (
        0 <= m <= missionaries
        and 0 <= c <= cannibals
        and bank_is_safe(m, c)
        and bank_is_safe(missionaries - m, cannibals - c)
    )


def river_successors(
    state: RiverState, missionaries: int, cannibals: int, capacity: int
) -> list[RiverState]:
    direction = -1 if state.boat_left else 1
    result = []
    for m in range(capacity + 1):
        for c in range(capacity + 1 - m):
            if m + c == 0:
                continue
            following = RiverState(
                state.missionaries_left + direction * m,
                state.cannibals_left + direction * c,
                not state.boat_left,
            )
            if is_legal(following, missionaries, cannibals):
                result.append(following)
    return result


def solve_river(
    missionaries: int, cannibals: int, capacity: int
) -> Optional[list[RiverState]]:
    """BFS that returns the states of a shortest path; None means no path."""
    if missionaries < 0 or cannibals < 0 or capacity <= 0:
        raise ValueError("invalid river puzzle")
    start = RiverState(missionaries, cannibals, True)
    parent: dict[RiverState, Optional[RiverState]] = {start: None}
    frontier = deque([start])
    while frontier:
        current = frontier.popleft()
        if current.missionaries_left == 0 and current.cannibals_left == 0:
            path = []
            cursor: Optional[RiverState] = current
            while cursor is not None:
                path.append(cursor)
                cursor = parent[cursor]  # None after the start state
            return path[::-1]
        for following in river_successors(
            current, missionaries, cannibals, capacity
        ):
            if following not in parent:
                parent[following] = current
                frontier.append(following)
    return None


def crossing_loads(path: list[RiverState]) -> list[tuple[int, int]]:
    """Each load is the change in the left bank between two states."""
    return [
        (
            abs(before.missionaries_left - after.missionaries_left),
            abs(before.cannibals_left - after.cannibals_left),
        )
        for before, after in zip(path, path[1:])
    ]


def shortest_cost(
    graph: list[list[tuple[int, int]]], start: int, goal: int
) -> Optional[int]:
    """Dijkstra with heapq; returns None when the goal is unreachable.

    Every edge is validated before the search, as the C++ starter requires.
    Checking edges only while expanding would miss those beyond the goal,
    because the search returns as soon as the goal is popped.
    """
    vertex_count = len(graph)
    if not (0 <= start < vertex_count and 0 <= goal < vertex_count):
        raise IndexError("vertex outside graph")
    for edges in graph:
        for neighbor, weight in edges:
            # Without this range check, graph[-1] would silently mean the
            # last vertex.
            if not 0 <= neighbor < vertex_count:
                raise IndexError("edge leads outside graph")
            if weight < 0:
                raise ValueError("negative edge cost")
    best: dict[int, int] = {start: 0}
    frontier = [(0, start)]  # heapq is a min-heap of (cost, vertex)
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


def min_crossing_time(minutes: list[int]) -> int:
    people = len(minutes)
    if not 1 <= people <= 16 or any(value <= 0 for value in minutes):
        raise ValueError("invalid crossing times")
    goal = (1 << (people + 1)) - 1  # everyone and the torch on the far side
    best = {0: 0}
    frontier = [(0, 0)]
    while frontier:
        cost, key = heapq.heappop(frontier)
        if cost != best[key]:
            continue
        if key == goal:
            return cost
        torch_far = bool(key >> people & 1)
        movable = [i for i in range(people) if bool(key >> i & 1) == torch_far]
        for i, j in itertools.combinations_with_replacement(movable, 2):
            following = key ^ (1 << i) ^ (1 << people)
            if j != i:
                following ^= 1 << j
            candidate = cost + max(minutes[i], minutes[j])
            if following not in best or candidate < best[following]:
                best[following] = candidate
                heapq.heappush(frontier, (candidate, following))
    raise AssertionError("the goal is always reachable")


# --- Hour 2: unpacking, match, reductions -----------------------------------


@dataclass(frozen=True)
class KeyPress:
    key: str


@dataclass(frozen=True)
class MouseClick:
    x: int
    y: int


@dataclass(frozen=True)
class Tick:
    seconds: float


Event = Union[KeyPress, MouseClick, Tick]


def describe(event: Event) -> str:
    # Closest model of std::visit: Python checks the cases at run time.
    match event:
        case KeyPress(key=key):
            return f"key {key}"
        case MouseClick(x=x, y=y):
            return f"click ({x},{y})"
        case Tick(seconds=seconds):
            return f"tick {int(seconds * 1000)} ms"
    raise TypeError(f"unhandled event {event!r}")


def all_of(*args: bool) -> bool:
    return all(args)  # all() of nothing is True, like (... && args)


def run_length_encode(text: str) -> list[tuple[str, int]]:
    return [(symbol, len(list(group))) for symbol, group in
            itertools.groupby(text)]


# --- Hour 3: laziness, protocols, formatting --------------------------------


def is_prime(value: int) -> bool:
    if value < 2:
        return False
    divisor = 2
    while divisor * divisor <= value:
        if value % divisor == 0:
            return False
        divisor += 1
    return True


def primes_from(start: int) -> Iterator[int]:
    return filter(is_prime, itertools.count(start))  # lazy, like views


class SupportsAdd(Protocol):
    def __add__(self, other: SupportsAdd) -> SupportsAdd: ...


def total(values: list[SupportsAdd], start: SupportsAdd) -> SupportsAdd:
    # Closest model of the Addable concept: the Protocol documents the
    # requirement, but only a static type checker enforces it.
    result = start
    for value in values:
        result = result + value
    return result


@dataclass(frozen=True)
class Money:
    cents: int

    def __add__(self, other: Money) -> Money:
        return Money(self.cents + other.cents)

    def __format__(self, spec: str) -> str:
        if spec:
            raise ValueError(f"unknown Money format {spec!r}")
        sign = "-" if self.cents < 0 else ""
        return f"{sign}${abs(self.cents) // 100}.{abs(self.cents) % 100:02}"


def main() -> None:
    path = solve_river(3, 3, 2)
    assert path is not None and len(path) - 1 == 11
    assert crossing_loads(path)[:3] == [(0, 2), (0, 1), (0, 2)]
    assert path[-1] == RiverState(0, 0, False)
    assert solve_river(4, 4, 2) is None
    assert not is_legal(RiverState(1, 0, True), 3, 3)

    graph = [[(1, 1), (2, 4)], [(2, 2), (3, 6)], [(3, 3)], []]
    assert shortest_cost(graph, 0, 3) == 6
    assert shortest_cost(graph, 3, 0) is None
    assert shortest_cost([[(1, 0)], []], 0, 1) == 0  # zero cost is allowed
    # S=0, G=1, X=2: G is popped before the negative edge X->G is expanded.
    for invalid, error in [
        ([[(1, 2), (2, 5)], [], [(1, -10)]], ValueError),
        ([[(0, -1)]], ValueError),  # start == goal returns before expanding
        ([[(-1, 1)], [], [(1, 1)]], IndexError),  # -1 must not mean vertex 2
    ]:
        try:
            shortest_cost(invalid, 0, 0 if len(invalid) == 1 else 1)
        except error:
            pass
        else:
            raise AssertionError(f"invalid graph accepted: {invalid}")
    assert min_crossing_time([1, 2, 5, 10]) == 17
    assert min_crossing_time([2, 4, 5, 10]) == 23

    values = [1, 2]
    x, y = values  # unpacking always binds to the same objects; ints are
    x = 10         # immutable, so rebinding x never changes the list
    assert values == [1, 2] and (x, y) == (10, 2)

    scores = {"Alice": 96, "Bob": 81}
    if (found := scores.get("Bob")) is not None:
        message = f"Bob now has {found}"
    assert message == "Bob now has 81"
    assert found == 81  # unlike a C++17 if initializer, still in scope

    events: list[Event] = [KeyPress("w"), MouseClick(3, 4), Tick(0.016)]
    assert [describe(event) for event in events] == [
        "key w", "click (3,4)", "tick 16 ms"]
    assert all_of() and all_of(3 > 2, 2 > 1) and sum([]) == 0

    xs, ys = [1.0, 2.0, 3.0], [4.0, 5.0, 6.0]
    assert sum(a * b for a, b in zip(xs, ys)) == 32.0
    assert functools.reduce(operator.sub, [1, 2, 3], 0) == -6
    assert run_length_encode("aaaabbbbbcccc") == [("a", 4), ("b", 5),
                                                  ("c", 4)]
    assert run_length_encode("") == []

    assert list(itertools.islice(primes_from(1_000_000), 5)) == [
        1000003, 1000033, 1000037, 1000039, 1000081]
    squares = (2 * n * n - 1 for n in [17, 5, 41])
    assert [value for value in squares if is_prime(value)] == [577, 3361]

    assert total([Money(150), Money(275)], Money(0)) == Money(425)
    assert total([1, 2, 3], 0) == 6 and total(["con", "cept"], "") == "concept"
    try:
        total([object()], object())
    except TypeError:
        pass  # the missing __add__ is found only when the code runs
    else:
        raise AssertionError("an object without __add__ was added")
    assert f"{Money(150)} {Money(-5)}" == "$1.50 -$0.05"
    try:
        f"{Money(1):q}"
    except ValueError:
        pass
    else:
        raise AssertionError("unknown format spec was accepted")
    print("Week 15 Python contrasts passed.")


if __name__ == "__main__":
    main()
