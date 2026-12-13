"""Runnable Python contrasts for the Week 14 graph-search examples."""

from __future__ import annotations

from collections import deque
from dataclasses import dataclass
from typing import Optional

Graph = list[list[int]]


def validate_vertex(graph: Graph, vertex: int) -> None:
    if not 0 <= vertex < len(graph):
        raise IndexError("vertex outside graph")


def add_undirected_edge(graph: Graph, a: int, b: int) -> None:
    validate_vertex(graph, a)
    validate_vertex(graph, b)
    graph[a].append(b)
    try:
        graph[b].append(a)
    except MemoryError:
        graph[a].pop()
        raise


def dfs_visit(graph: Graph, vertex: int, visited: list[bool]) -> None:
    visited[vertex] = True
    for neighbor in graph[vertex]:
        validate_vertex(graph, neighbor)
        if not visited[neighbor]:
            dfs_visit(graph, neighbor, visited)


def dfs_order(graph: Graph, start: int) -> list[int]:
    """Vertices in discovery order, like the lecture's printing DFS."""
    validate_vertex(graph, start)
    visited = [False] * len(graph)
    order: list[int] = []

    def visit(vertex: int) -> None:
        visited[vertex] = True
        order.append(vertex)
        for neighbor in graph[vertex]:
            validate_vertex(graph, neighbor)
            if not visited[neighbor]:
                visit(neighbor)

    visit(start)
    return order


def reachable_dfs(graph: Graph, start: int, goal: int) -> bool:
    validate_vertex(graph, start)
    validate_vertex(graph, goal)
    visited = [False] * len(graph)
    dfs_visit(graph, start, visited)
    return visited[goal]


def component_sizes(graph: Graph) -> list[int]:
    visited = [False] * len(graph)
    sizes: list[int] = []
    for start in range(len(graph)):
        if visited[start]:
            continue
        visited[start] = True
        stack = [start]
        size = 0
        while stack:
            current = stack.pop()
            size += 1
            for neighbor in graph[current]:
                validate_vertex(graph, neighbor)
                if not visited[neighbor]:
                    visited[neighbor] = True
                    stack.append(neighbor)
        sizes.append(size)
    return sizes


def reconstruct_path(
    parent: list[Optional[int]], start: int, goal: int
) -> list[int]:
    path = [goal]
    while path[-1] != start:
        previous = parent[path[-1]]
        assert previous is not None
        path.append(previous)
    path.reverse()
    return path


def shortest_path(
    graph: Graph, start: int, goal: int
) -> Optional[list[int]]:
    validate_vertex(graph, start)
    validate_vertex(graph, goal)
    parent: list[Optional[int]] = [None] * len(graph)
    parent[start] = start
    frontier = deque([start])

    while frontier:
        current = frontier.popleft()
        if current == goal:
            return reconstruct_path(parent, start, goal)
        for next_vertex in graph[current]:
            validate_vertex(graph, next_vertex)
            if parent[next_vertex] is None:
                parent[next_vertex] = current
                frontier.append(next_vertex)
    return None


def multi_source_distances(
    graph: Graph, sources: list[int]
) -> list[Optional[int]]:
    distance: list[Optional[int]] = [None] * len(graph)
    frontier: deque[int] = deque()
    for source in sources:
        validate_vertex(graph, source)
        if distance[source] is None:
            distance[source] = 0
            frontier.append(source)
    while frontier:
        current = frontier.popleft()
        current_distance = distance[current]
        assert current_distance is not None
        for neighbor in graph[current]:
            validate_vertex(graph, neighbor)
            if distance[neighbor] is None:
                distance[neighbor] = current_distance + 1
                frontier.append(neighbor)
    return distance


def shortest_grid_distance(
    grid: list[str], starts: list[tuple[int, int]], target: tuple[int, int]
) -> Optional[int]:
    if not grid or not grid[0]:
        raise ValueError("grid must be nonempty")
    if any(len(row) != len(grid[0]) for row in grid):
        raise ValueError("grid must be rectangular")
    rows = len(grid)
    columns = len(grid[0])

    def is_open(position: tuple[int, int]) -> bool:
        row, column = position
        return (
            0 <= row < rows
            and 0 <= column < columns
            and grid[row][column] != "#"
        )

    if not is_open(target):
        raise ValueError("target must be an open grid cell")
    distance: list[list[Optional[int]]] = [
        [None] * columns for _ in range(rows)
    ]
    frontier: deque[tuple[int, int]] = deque()
    for source in starts:
        if not is_open(source):
            raise ValueError("every source must be an open grid cell")
        row, column = source
        if distance[row][column] is None:
            distance[row][column] = 0
            frontier.append(source)

    directions = ((1, 0), (-1, 0), (0, 1), (0, -1))
    while frontier:
        row, column = frontier.popleft()
        current_distance = distance[row][column]
        assert current_distance is not None
        if (row, column) == target:
            return current_distance
        for row_offset, column_offset in directions:
            next_position = (row + row_offset, column + column_offset)
            if not is_open(next_position):
                continue
            next_row, next_column = next_position
            if distance[next_row][next_column] is None:
                distance[next_row][next_column] = current_distance + 1
                frontier.append(next_position)
    return None


def are_neighbors(
    left: tuple[int, int], right: tuple[int, int], radius: int
) -> bool:
    if radius < 0:
        raise ValueError("negative radius")
    dx = left[0] - right[0]
    dy = left[1] - right[1]
    return dx * dx + dy * dy <= radius * radius


@dataclass(frozen=True, order=True)
class State:
    a: int
    b: int


@dataclass(frozen=True)
class Transition:
    state: State
    action: str


@dataclass(frozen=True)
class SolutionStep:
    state: State
    action: str


def successors(state: State, cap_a: int, cap_b: int) -> list[Transition]:
    if (
        cap_a < 0
        or cap_b < 0
        or not 0 <= state.a <= cap_a
        or not 0 <= state.b <= cap_b
    ):
        raise ValueError("invalid jug state or capacity")
    result = [
        Transition(State(cap_a, state.b), "fill A"),
        Transition(State(state.a, cap_b), "fill B"),
        Transition(State(0, state.b), "empty A"),
        Transition(State(state.a, 0), "empty B"),
    ]
    a_to_b = min(state.a, cap_b - state.b)
    result.append(
        Transition(
            State(state.a - a_to_b, state.b + a_to_b), "pour A into B"
        )
    )
    b_to_a = min(state.b, cap_a - state.a)
    result.append(
        Transition(
            State(state.a + b_to_a, state.b - b_to_a), "pour B into A"
        )
    )
    return result


def is_valid_state(state: State, cap_a: int, cap_b: int) -> bool:
    return 0 <= state.a <= cap_a and 0 <= state.b <= cap_b


def reconstruct_steps(
    discovered: dict[State, tuple[Optional[State], str]], goal: State
) -> list[SolutionStep]:
    steps: list[SolutionStep] = []
    cursor: Optional[State] = goal
    while cursor is not None:
        parent, action = discovered[cursor]
        steps.append(SolutionStep(cursor, action))
        cursor = parent  # None after the start state
    steps.reverse()
    return steps


def shortest_jug_solution(
    cap_a: int, cap_b: int, target: int
) -> Optional[list[SolutionStep]]:
    """BFS over jug states; None means a valid but unreachable target.

    A target larger than both jugs is valid input that is never reached, so it
    returns None, as the C++ Solve does.
    """
    if cap_a <= 0 or cap_b <= 0 or target < 0:
        raise ValueError("invalid jug capacity or target")
    start = State(0, 0)
    discovered: dict[State, tuple[Optional[State], str]] = {
        start: (None, "start")
    }
    frontier = deque([start])
    while frontier:
        current = frontier.popleft()
        if current.a == target or current.b == target:
            return reconstruct_steps(discovered, current)
        for transition in successors(current, cap_a, cap_b):
            if transition.state not in discovered:
                discovered[transition.state] = (current, transition.action)
                frontier.append(transition.state)
    return None


def main() -> None:
    graph: Graph = [[] for _ in range(6)]
    add_undirected_edge(graph, 0, 1)
    add_undirected_edge(graph, 1, 2)
    add_undirected_edge(graph, 3, 4)
    assert reachable_dfs(graph, 0, 2)
    assert not reachable_dfs(graph, 0, 5)
    assert component_sizes(graph) == [3, 2, 1]
    assert shortest_path(graph, 0, 2) == [0, 1, 2]
    assert shortest_path(graph, 0, 5) is None
    assert multi_source_distances(graph, [0, 4]) == [0, 1, 2, 1, 0, None]
    assert shortest_grid_distance(["..#", "..."], [(0, 0)], (1, 2)) == 3
    try:
        reachable_dfs(graph, -1, 2)
    except IndexError:
        pass
    else:
        raise AssertionError("negative vertex was accepted")

    assert are_neighbors((0, 0), (3, 4), 5)
    assert not are_neighbors((0, 0), (3, 4), 4)

    # The lecture graph A..F and the Try it now answers.
    lecture: Graph = [[1, 2], [0, 3, 4], [0, 4, 5], [1], [1, 2], [2]]
    assert "".join(chr(ord("A") + v) for v in dfs_order(lecture, 0)) == (
        "ABDECF")
    paths = [shortest_path(lecture, 0, goal) for goal in (4, 5, 3)]
    assert paths == [[0, 1, 4], [0, 2, 5], [0, 1, 3]]  # ABE ACF ABD
    assert [are_neighbors((0, 0), p, r) for p, r in
            [((3, 4), 5), ((4, 4), 5), ((0, 0), 0), ((6, 8), 5)]] == [
        True, False, True, False]
    rescue_map = ["S.#T", "..#.", "S..T"]
    sources = [(0, 0), (2, 0)]
    upper = shortest_grid_distance(rescue_map, sources, (0, 3))
    lower = shortest_grid_distance(rescue_map, sources, (2, 3))
    assert (upper, lower) == (5, 3) and max(upper, lower) == 5
    walled = ["S.#T", "..##", "S..T"]
    assert shortest_grid_distance(walled, sources, (0, 3)) is None

    initial = State(0, 0)
    transitions = successors(initial, 3, 5)
    assert len(transitions) == 6
    assert all(
        is_valid_state(transition.state, 3, 5)
        for transition in transitions
    )
    solution = shortest_jug_solution(3, 5, 4)
    assert solution is not None and solution[-1].state.b == 4
    assert len(solution) == 7 and solution[-1].state == State(3, 4)
    assert shortest_jug_solution(4, 6, 5) is None
    assert shortest_jug_solution(3, 5, 6) is None  # larger than both jugs
    for capacities_and_target in [(0, 5, 1), (3, 5, -1)]:
        try:
            shortest_jug_solution(*capacities_and_target)
        except ValueError:
            pass
        else:
            raise AssertionError(
                f"invalid jug input accepted: {capacities_and_target}"
            )
    try:
        successors(State(4, 0), 3, 5)
    except ValueError:
        pass
    else:
        raise AssertionError("invalid jug state was accepted")
    print("Week 14 Python contrasts passed.")


if __name__ == "__main__":
    main()
