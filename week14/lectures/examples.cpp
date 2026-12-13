#include <algorithm>
#include <cstddef>
#include <iostream>
#include <limits>
#include <map>
#include <optional>
#include <queue>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using Graph = std::vector<std::vector<int>>;

static std::size_t DfsSize(const Graph& graph, int start,
                           std::vector<char>& visited) {
  if (start < 0 || static_cast<std::size_t>(start) >= graph.size() ||
      visited.size() != graph.size()) {
    throw std::invalid_argument{"DFS vertex or visited-array size is invalid"};
  }
  const std::size_t index = static_cast<std::size_t>(start);
  visited[index] = 1;
  std::size_t size = 1;
  for (const int neighbor : graph[index]) {
    if (neighbor < 0 || static_cast<std::size_t>(neighbor) >= graph.size()) {
      throw std::invalid_argument{"graph contains an invalid neighbor"};
    }
    if (!visited[static_cast<std::size_t>(neighbor)]) {
      size += DfsSize(graph, neighbor, visited);
    }
  }
  return size;
}

using Cell = std::pair<int, int>;
using CharGrid = std::vector<std::vector<char>>;
using DistanceGrid = std::vector<std::vector<std::size_t>>;

constexpr std::size_t kUnvisited = std::numeric_limits<std::size_t>::max();

static void ValidateGrid(const CharGrid& grid) {
  if (grid.empty() || grid.front().empty()) {
    throw std::invalid_argument{"grid must be nonempty"};
  }
  if (grid.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()) ||
      grid.front().size() >
          static_cast<std::size_t>(std::numeric_limits<int>::max()) ||
      grid.size() >
          std::numeric_limits<std::size_t>::max() / grid.front().size()) {
    throw std::length_error{"grid dimensions are too large"};
  }
  for (const auto& row : grid) {
    if (row.size() != grid.front().size()) {
      throw std::invalid_argument{"grid must be rectangular"};
    }
  }
}

// Requires a grid that has already passed ValidateGrid.
static bool IsOpenCell(const CharGrid& grid, Cell cell) {
  const auto [row, column] = cell;
  return row >= 0 && row < static_cast<int>(grid.size()) && column >= 0 &&
         column < static_cast<int>(grid.front().size()) &&
         grid[row][column] != '#';
}

// Multi-source BFS: every source starts at distance zero, so each reachable
// cell receives its distance from the nearest source.
static DistanceGrid MultiSourceDistances(const CharGrid& grid,
                                         const std::vector<Cell>& sources) {
  ValidateGrid(grid);
  DistanceGrid distance(
      grid.size(), std::vector<std::size_t>(grid.front().size(), kUnvisited));
  std::queue<Cell> frontier;
  for (const auto& source : sources) {
    if (!IsOpenCell(grid, source)) {
      throw std::invalid_argument{"every source must be an open grid cell"};
    }
    auto& entry = distance[source.first][source.second];
    if (entry == kUnvisited) {
      entry = 0;  // mark when enqueued
      frontier.push(source);
    }
  }

  constexpr int kDirections[4][2]{{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  while (!frontier.empty()) {
    const auto [row, column] = frontier.front();
    frontier.pop();
    for (const auto& direction : kDirections) {
      const Cell next{row + direction[0], column + direction[1]};
      if (IsOpenCell(grid, next) &&
          distance[next.first][next.second] == kUnvisited) {
        distance[next.first][next.second] = distance[row][column] + 1;
        frontier.push(next);
      }
    }
  }
  return distance;
}

static std::optional<std::size_t> ShortestDistance(
    const CharGrid& grid, const std::vector<Cell>& sources, Cell target) {
  ValidateGrid(grid);
  if (!IsOpenCell(grid, target)) {
    throw std::invalid_argument{"target must be an open grid cell"};
  }
  const DistanceGrid distance = MultiSourceDistances(grid, sources);
  const std::size_t value = distance[target.first][target.second];
  if (value == kUnvisited) {
    return std::nullopt;
  }
  return value;
}

// Time at which every required target has been reached. An empty target list
// is complete at time zero; one unreachable target makes completion impossible.
static std::optional<std::size_t> CompletionTime(
    const CharGrid& grid, const std::vector<Cell>& sources,
    const std::vector<Cell>& targets) {
  ValidateGrid(grid);
  for (const auto& target : targets) {
    if (!IsOpenCell(grid, target)) {
      throw std::invalid_argument{"every target must be an open grid cell"};
    }
  }
  const DistanceGrid distance = MultiSourceDistances(grid, sources);
  std::size_t latest = 0;
  for (const auto& target : targets) {
    const std::size_t value = distance[target.first][target.second];
    if (value == kUnvisited) {
      return std::nullopt;
    }
    latest = std::max(latest, value);
  }
  return latest;
}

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

static std::vector<Transition> Successors(State state, int cap_a, int cap_b) {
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

static bool IsGoal(State state, int target) {
  return state.a == target || state.b == target;
}

// Follows parent records back from the goal, then reverses them.
static std::vector<SolutionStep> ReconstructSteps(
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

// Returns no value for a valid but unreachable target, including one larger
// than both jugs.
static std::optional<std::vector<SolutionStep>> ShortestJugSolution(
    int cap_a, int cap_b, int target) {
  if (cap_a <= 0 || cap_b <= 0 || target < 0) {
    throw std::invalid_argument{"invalid jug capacity or target"};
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
  const Graph graph{{1}, {0, 2}, {1}, {}};
  std::vector<char> visited(graph.size(), 0);
  std::cout << "component size = " << DfsSize(graph, 0, visited) << '\n';

  const CharGrid grid{{'.', '.', '#'}, {'.', '.', '.'}};
  const auto distance = ShortestDistance(grid, {{0, 0}}, {1, 2});
  if (distance) {
    std::cout << "distance = " << *distance << '\n';
  } else {
    std::cout << "target is unreachable\n";
  }

  // The map from the lecture's multi-source trace: S.#T / ..#. / S..T
  CharGrid map{
      {'S', '.', '#', 'T'}, {'.', '.', '#', '.'}, {'S', '.', '.', 'T'}};
  const std::vector<Cell> sources{{0, 0}, {2, 0}};
  const std::vector<Cell> targets{{0, 3}, {2, 3}};
  const DistanceGrid layers = MultiSourceDistances(map, sources);
  for (const auto& row : layers) {
    for (const std::size_t value : row) {
      if (value == kUnvisited) {
        std::cout << " -1";
      } else {
        std::cout << ' ' << value;
      }
    }
    std::cout << '\n';
  }
  const auto completion = CompletionTime(map, sources, targets);
  std::cout << "completion time = " << completion.value_or(kUnvisited) << '\n';
  map[1][3] = '#';  // wall below the upper target
  std::cout << (CompletionTime(map, sources, targets)
                    ? "still complete\n"
                    : "with the extra wall, completion is impossible\n");

  const CharGrid separated{{'.', '#', '.'}};
  if (ShortestDistance(separated, {{0, 0}}, {0, 2})) {
    throw std::logic_error{"blocked grid unexpectedly had a path"};
  }

  const auto solution = ShortestJugSolution(3, 5, 4);
  if (!solution) {
    std::cout << "jug target is unreachable\n";
    return 0;
  }
  for (const SolutionStep& step : *solution) {
    std::cout << step.action << ": (" << step.state.a << ", " << step.state.b
              << ")\n";
  }
  if (ShortestJugSolution(2, 4, 3) || ShortestJugSolution(3, 5, 6)) {
    throw std::logic_error{"unreachable jug target was accepted"};
  }
}
