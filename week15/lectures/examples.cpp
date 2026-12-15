// Week 15 complete examples (C++17).
// Hour 1: breadth-first and weighted (Dijkstra) state-space search.
// Hour 2: structured bindings, if-with-initializer, variant visitors, fold
//         expressions, and reductions.
// The C++20 material lives in examples_cpp20.cpp.

#include <algorithm>
#include <cstddef>
#include <functional>
#include <iostream>
#include <map>
#include <numeric>
#include <optional>
#include <queue>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

// ---------------------------------------------------------------------------
// 1. Missionaries and cannibals: an unweighted state graph searched with BFS.
// ---------------------------------------------------------------------------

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

// Who rides in the boat for one crossing.
struct Load {
  int missionaries;
  int cannibals;
};

// One successor: the action and the state it leads to.
struct RiverMove {
  Load load;
  RiverState next;
};

// How a state was first reached; the start has no parent.
struct RiverDiscovery {
  std::optional<RiverState> parent;
  Load load;
};

// One line of a solution; the start's load is {0, 0}.
struct RiverStep {
  Load load;
  RiverState state;
};

struct RiverPuzzle {
  int missionaries;
  int cannibals;
  int boat_capacity;
};

// A bank is safe when it has no missionaries or at least as many missionaries
// as cannibals.
static bool BankIsSafe(int missionaries, int cannibals) {
  return missionaries == 0 || missionaries >= cannibals;
}

static bool IsLegal(const RiverPuzzle& puzzle, const RiverState& state) {
  const int m = state.missionaries_left;
  const int c = state.cannibals_left;
  return m >= 0 && m <= puzzle.missionaries && c >= 0 &&
         c <= puzzle.cannibals && BankIsSafe(m, c) &&
         BankIsSafe(puzzle.missionaries - m, puzzle.cannibals - c);
}

static std::vector<RiverMove> RiverSuccessors(const RiverPuzzle& puzzle,
                                              const RiverState& state) {
  std::vector<RiverMove> result;
  const int direction = state.boat_left ? -1 : +1;  // change to the left bank
  for (int m = 0; m <= puzzle.boat_capacity; ++m) {
    for (int c = 0; m + c <= puzzle.boat_capacity; ++c) {
      if (m + c == 0) {
        continue;  // the boat cannot cross empty
      }
      const RiverState next{state.missionaries_left + direction * m,
                            state.cannibals_left + direction * c,
                            !state.boat_left};
      if (IsLegal(puzzle, next)) {
        result.push_back({{m, c}, next});
      }
    }
  }
  return result;
}

// Follows parent links from the goal back to the start, then reverses them.
static std::vector<RiverStep> ReconstructRiverSteps(
    const std::map<RiverState, RiverDiscovery>& discovered, RiverState goal) {
  std::vector<RiverStep> steps;
  std::optional<RiverState> cursor = goal;
  while (cursor) {
    const RiverDiscovery& record = discovered.at(*cursor);
    steps.push_back({record.load, *cursor});
    cursor = record.parent;  // empty after the start state
  }
  std::reverse(steps.begin(), steps.end());
  return steps;
}

// Returns the steps of a shortest solution, or no value if none exists.
static std::optional<std::vector<RiverStep>> SolveRiver(
    const RiverPuzzle& puzzle) {
  if (puzzle.missionaries < 0 || puzzle.cannibals < 0 ||
      puzzle.boat_capacity <= 0) {
    throw std::invalid_argument{"invalid river puzzle"};
  }
  const RiverState start{puzzle.missionaries, puzzle.cannibals, true};
  std::map<RiverState, RiverDiscovery> discovered{
      {start, {std::nullopt, {0, 0}}}};
  std::queue<RiverState> frontier;
  frontier.push(start);
  while (!frontier.empty()) {
    const RiverState current = frontier.front();
    frontier.pop();
    if (current.missionaries_left == 0 && current.cannibals_left == 0) {
      return ReconstructRiverSteps(discovered, current);
    }
    for (const auto& [load, next] : RiverSuccessors(puzzle, current)) {
      // emplace records only a first discovery, which BFS makes shortest.
      if (discovered.emplace(next, RiverDiscovery{current, load}).second) {
        frontier.push(next);
      }
    }
  }
  return std::nullopt;
}

// ---------------------------------------------------------------------------
// 2. Dijkstra: an explicit weighted graph, then the bridge-and-torch puzzle.
// ---------------------------------------------------------------------------

// Directed weighted graph: graph[u] lists (v, cost) pairs.
using WeightedGraph = std::vector<std::vector<std::pair<int, int>>>;

// Returns the least total cost from start to goal, or no value if goal is
// unreachable. Every edge is validated before the search: the loop returns
// when the goal is popped, so it might never expand a bad edge.
static std::optional<int> ShortestCost(const WeightedGraph& graph, int start,
                                       int goal) {
  const int vertex_count = static_cast<int>(graph.size());
  const auto is_vertex = [vertex_count](int vertex) {
    return 0 <= vertex && vertex < vertex_count;
  };
  if (!is_vertex(start) || !is_vertex(goal)) {
    throw std::invalid_argument{"vertex outside graph"};
  }
  for (const auto& edges : graph) {
    for (const auto& [neighbor, cost] : edges) {
      if (!is_vertex(neighbor) || cost < 0) {
        throw std::invalid_argument{"invalid edge"};
      }
    }
  }

  constexpr int kUnreached = -1;
  std::vector<int> best(graph.size(), kUnreached);
  using Entry = std::pair<int, int>;  // (cost so far, vertex)
  std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> frontier;
  best[start] = 0;
  frontier.push({0, start});
  while (!frontier.empty()) {
    const auto [cost, vertex] = frontier.top();
    frontier.pop();
    if (cost != best[vertex]) {
      continue;  // stale entry
    }
    if (vertex == goal) {
      return cost;  // finalized
    }
    for (const auto& [neighbor, edge_cost] : graph[vertex]) {
      const int candidate = cost + edge_cost;
      if (best[neighbor] == kUnreached || candidate < best[neighbor]) {
        best[neighbor] = candidate;
        frontier.push({candidate, neighbor});
      }
    }
  }
  return std::nullopt;
}

// Bit i of `far` is 1 when person i has crossed; `torch_far` records the torch.
struct TorchState {
  unsigned far;
  bool torch_far;
};

static std::size_t Encode(TorchState state, std::size_t people) {
  return state.far | (static_cast<std::size_t>(state.torch_far) << people);
}

static TorchState Decode(std::size_t key, std::size_t people) {
  return {static_cast<unsigned>(key & ((std::size_t{1} << people) - 1)),
          ((key >> people) & 1U) != 0};
}

struct Crossing {
  TorchState next;
  int minutes;
};

static std::vector<Crossing> TorchSuccessors(TorchState state,
                                             const std::vector<int>& minutes) {
  std::vector<Crossing> result;
  const std::size_t people = minutes.size();
  const auto on_torch_side = [&](std::size_t person) {
    const bool is_far = ((state.far >> person) & 1U) != 0;
    return is_far == state.torch_far;
  };
  for (std::size_t i = 0; i < people; ++i) {
    if (!on_torch_side(i)) {
      continue;
    }
    for (std::size_t j = i; j < people; ++j) {  // j == i means i walks alone
      if (!on_torch_side(j)) {
        continue;
      }
      const unsigned movers = (1U << i) | (1U << j);
      result.push_back({{state.far ^ movers, !state.torch_far},
                        std::max(minutes[i], minutes[j])});
    }
  }
  return result;
}

struct TorchStep {
  TorchState state;
  int elapsed;
};

static std::vector<TorchStep> SolveTorch(const std::vector<int>& minutes) {
  const std::size_t people = minutes.size();
  if (people == 0 || people > 16) {
    throw std::invalid_argument{"between 1 and 16 people are supported"};
  }
  for (const int value : minutes) {
    if (value <= 0) {
      throw std::invalid_argument{"crossing times must be positive"};
    }
  }

  constexpr int kUnreached = -1;
  const std::size_t state_count = std::size_t{1} << (people + 1);
  std::vector<int> best(state_count, kUnreached);
  std::vector<std::size_t> parent(state_count);
  using Entry = std::pair<int, std::size_t>;  // (elapsed minutes, state key)
  std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> frontier;

  const std::size_t start = Encode({0U, false}, people);
  const std::size_t goal =
      Encode({static_cast<unsigned>((1U << people) - 1), true}, people);
  best[start] = 0;
  parent[start] = start;
  frontier.push({0, start});

  while (!frontier.empty()) {
    const auto [elapsed, key] = frontier.top();
    frontier.pop();
    if (elapsed != best[key]) {
      continue;  // stale entry: a cheaper route was already recorded
    }
    if (key == goal) {
      break;  // finalized: no cheaper route to the goal can appear later
    }
    for (const Crossing& crossing :
         TorchSuccessors(Decode(key, people), minutes)) {
      const std::size_t next = Encode(crossing.next, people);
      const int candidate = elapsed + crossing.minutes;
      if (best[next] == kUnreached || candidate < best[next]) {
        best[next] = candidate;  // relax, but do not finalize yet
        parent[next] = key;
        frontier.push({candidate, next});
      }
    }
  }

  std::vector<TorchStep> path;
  for (std::size_t key = goal;; key = parent[key]) {
    path.push_back({Decode(key, people), best[key]});
    if (key == start) {
      break;
    }
  }
  std::reverse(path.begin(), path.end());
  return path;
}

static std::string Banks(TorchState state, std::size_t people) {
  std::string near;
  std::string far;
  for (std::size_t i = 0; i < people; ++i) {
    const char label = static_cast<char>('A' + i);
    (((state.far >> i) & 1U) != 0 ? far : near) += label;
  }
  return (state.torch_far ? near + " | " + far + "*" : near + "* | " + far);
}

// ---------------------------------------------------------------------------
// 3. C++17 vocabulary: structured bindings, if-with-initializer, variant.
// ---------------------------------------------------------------------------

struct Division {
  int quotient;
  int remainder;
};

static Division Divide(int dividend, int divisor) {
  if (divisor == 0) {
    throw std::invalid_argument{"division by zero"};
  }
  return {dividend / divisor, dividend % divisor};
}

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

// The overloaded helper turns several lambdas into one visitor object.
template <class... Ts>
struct Overloaded : Ts... {
  using Ts::operator()...;
};
template <class... Ts>
Overloaded(Ts...) -> Overloaded<Ts...>;  // deduction guide, required in C++17

static std::string Describe(const Event& event) {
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

// ---------------------------------------------------------------------------
// 4. Variadic templates and fold expressions.
// ---------------------------------------------------------------------------

template <class... Args>
bool AllOf(Args... args) {
  return (... && args);  // unary left fold; an empty pack yields true
}

template <class... Args>
auto Sum(Args... args) {
  return (0 + ... + args);  // binary left fold; the 0 handles an empty pack
}

template <class T, class... Args>
void PushBackAll(std::vector<T>& values, Args&&... args) {
  (values.push_back(std::forward<Args>(args)), ...);  // comma fold, in order
}

// ---------------------------------------------------------------------------
// 5. Reductions and run-length encoding.
// ---------------------------------------------------------------------------

static std::vector<std::pair<char, int>> RunLengthEncode(
    const std::string& text) {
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

static bool IsPalindrome(const std::vector<int>& values) {
  return std::equal(values.begin(), values.begin() + values.size() / 2,
                    values.rbegin());
}

int main() {
  // 1. BFS on the river puzzle.
  const RiverPuzzle classic{3, 3, 2};
  if (const auto steps = SolveRiver(classic); steps) {
    std::cout << "river crossings = " << steps->size() - 1 << '\n';
    for (std::size_t i = 0; i < steps->size(); ++i) {
      const auto& [load, state] = (*steps)[i];
      const auto& [m, c, boat_left] = state;
      if (i == 0) {
        std::cout << "  start          ";
      } else {
        std::cout << "  " << (i < 10 ? " " : "") << i << ". "
                  << load.missionaries << "M " << load.cannibals << "C "
                  << (boat_left ? "<- " : "-> ");
      }
      std::cout << "left " << m << "M " << c << "C | right "
                << classic.missionaries - m << "M " << classic.cannibals - c
                << "C\n";
    }
  }
  std::cout << "4M4C, boat 2: "
            << (SolveRiver({4, 4, 2}) ? "solvable" : "no solution") << '\n';

  // 2. Dijkstra on the lecture's trace graph (S=0, A=1, B=2, C=3), then on
  // the bridge-and-torch puzzle.
  const WeightedGraph trace{{{1, 1}, {2, 4}}, {{2, 2}, {3, 6}}, {{3, 3}}, {}};
  std::cout << "trace graph cost to C = " << ShortestCost(trace, 0, 3).value()
            << '\n';
  if (ShortestCost(trace, 3, 0)) {
    throw std::logic_error{"unreachable vertex was given a cost"};
  }
  for (const WeightedGraph& invalid :
       {WeightedGraph{{{1, 2}, {2, 5}}, {}, {{1, -10}}},  // edge beyond goal
        WeightedGraph{{{-1, 1}}, {}}}) {
    try {
      (void)ShortestCost(invalid, 0, 1);
      throw std::logic_error{"invalid graph was accepted"};
    } catch (const std::invalid_argument&) {
    }
  }

  for (const std::vector<int>& minutes :
       {std::vector<int>{1, 2, 5, 10}, std::vector<int>{2, 4, 5, 10}}) {
    const auto steps = SolveTorch(minutes);
    std::cout << "torch total = " << steps.back().elapsed << '\n';
    for (const auto& [state, elapsed] : steps) {
      std::cout << "  " << elapsed << ": " << Banks(state, minutes.size())
                << '\n';
    }
  }

  // 3. Structured bindings, if-with-initializer, and variant.
  const auto [quotient, remainder] = Divide(14, 3);
  std::cout << "14 / 3 = " << quotient << " r " << remainder << '\n';

  std::map<std::string, int> scores{{"Alice", 95}, {"Bob", 80}};
  for (auto& [name, score] : scores) {
    score += 1;  // `name` is const because map keys are const
  }
  if (const auto found = scores.find("Bob"); found != scores.end()) {
    std::cout << found->first << " now has " << found->second << '\n';
  }

  const std::vector<Event> events{KeyPress{'w'}, MouseClick{3, 4}, Tick{0.016}};
  for (const Event& event : events) {
    std::cout << Describe(event) << '\n';
  }

  // 4. Fold expressions.
  std::vector<int> values;
  PushBackAll(values, 6, 7, 42, 13);
  std::cout << std::boolalpha << AllOf(3 > 2, 2 > 1, 5 > 4) << ' ' << AllOf()
            << ' ' << Sum(1, 2, 3, 4, 5, 6, 7) << ' ' << Sum() << ' '
            << values.size() << '\n';

  // 5. Reductions.
  const std::vector<double> x{1.0, 2.0, 3.0};
  const std::vector<double> y{4.0, 5.0, 6.0};
  std::cout << std::transform_reduce(x.begin(), x.end(), y.begin(), 0.0) << ' '
            << std::transform_reduce(x.begin(), x.end(), 0.0, std::plus<>{},
                                     [](double v) { return v * v; })
            << ' ' << std::reduce(x.begin(), x.end(), 0.0) << '\n';
  for (const auto& [symbol, count] : RunLengthEncode("aaaabbbbbcccc")) {
    std::cout << '(' << count << ',' << symbol << ") ";
  }
  std::cout << '\n'
            << IsPalindrome({1, 2, 3, 4, 5, 4, 3, 2, 1}) << ' '
            << IsPalindrome({1, 2}) << '\n';
}
