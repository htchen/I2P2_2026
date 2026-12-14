// Week 15 starter for Hours 1-2 (C++17).
// Compile: c++ -std=c++17 -Wall -Wextra -Wpedantic week15_starter.cpp

#include <cstddef>
#include <functional>
#include <iostream>
#include <optional>
#include <queue>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

// ---------------------------------------------------------------------------
// Hour 1: weighted search.
// ---------------------------------------------------------------------------

// Directed weighted graph: graph[u] lists (v, cost) pairs.
using WeightedGraph = std::vector<std::vector<std::pair<int, int>>>;

// Returns the least total cost from start to goal, or no value if goal is
// unreachable. Throws std::invalid_argument for an invalid vertex or a
// negative edge cost.
std::optional<int> ShortestCost(const WeightedGraph& graph, int start,
                                int goal) {
  // TODO: validate every vertex and edge before the search, then run Dijkstra
  // with a min-priority queue of (cost, vertex) pairs. Skip stale entries when
  // they are popped.
  (void)graph;
  (void)start;
  (void)goal;
  return std::nullopt;
}

// Returns the least total time for everyone to cross the bridge. Throws
// std::invalid_argument for an empty list, more than 16 people, or a
// nonpositive time.
int MinCrossingTime(const std::vector<int>& minutes) {
  // TODO: encode (people on the far side, torch side) as a bitmask and run
  // Dijkstra. One or two people on the torch side cross together at the
  // slower person's pace.
  (void)minutes;
  return 0;
}

// ---------------------------------------------------------------------------
// Hour 2: expressive C++17.
// ---------------------------------------------------------------------------

struct Move {
  int dx;
  int dy;
};
struct Damage {
  int amount;
};
struct Heal {
  int amount;
};
using Command = std::variant<Move, Damage, Heal>;

struct Player {
  int x = 0;
  int y = 0;
  int health = 100;  // invariant: 0 <= health <= 100
};

template <class... Ts>
struct Overloaded : Ts... {
  using Ts::operator()...;
};
template <class... Ts>
Overloaded(Ts...) -> Overloaded<Ts...>;

// Applies one command. Damage and Heal clamp health to [0, 100]; a negative
// Damage or Heal amount throws std::invalid_argument.
void Apply(Player& player, const Command& command) {
  // TODO: use std::visit with Overloaded and one lambda per alternative.
  (void)player;
  (void)command;
}

// Returns true when every argument is greater than zero. With no arguments it
// returns true.
template <class... Args>
bool AllPositive(Args... args) {
  // TODO: replace with one fold expression.
  (void)sizeof...(args);
  return false;
}

// Returns (symbol, count) runs in order; an empty string gives no runs.
std::vector<std::pair<char, int>> RunLengthEncode(const std::string& text) {
  // TODO: extend the last run or start a new one for each character.
  (void)text;
  return {};
}

static bool Check(bool condition, const char* message) {
  if (!condition) {
    std::cerr << "check failed: " << message << '\n';
    return false;
  }
  return true;
}

template <class Function>
static bool Throws(Function function) {
  try {
    function();
  } catch (const std::invalid_argument&) {
    return true;
  }
  return false;
}

int main() {
  // The lecture's trace graph: S=0, A=1, B=2, C=3.
  const WeightedGraph graph{{{1, 1}, {2, 4}}, {{2, 2}, {3, 6}}, {{3, 3}}, {}};
  if (!Check(ShortestCost(graph, 0, 3) == 6 && ShortestCost(graph, 0, 0) == 0 &&
                 !ShortestCost(graph, 3, 0),
             "Dijkstra costs, including an unreachable goal")) {
    return 1;
  }
  if (!Check(Throws([&] { (void)ShortestCost(graph, 0, 4); }) &&
                 Throws([] { (void)ShortestCost({{{0, -1}}}, 0, 0); }),
             "invalid vertices and negative costs are rejected")) {
    return 1;
  }

  if (!Check(MinCrossingTime({1, 2, 5, 10}) == 17 &&
                 MinCrossingTime({2, 4, 5, 10}) == 23 &&
                 MinCrossingTime({5}) == 5 && MinCrossingTime({1, 2}) == 2,
             "bridge and torch minimum times")) {
    return 1;
  }
  if (!Check(Throws([] { (void)MinCrossingTime({}); }) &&
                 Throws([] { (void)MinCrossingTime({1, 0}); }),
             "invalid crossing input is rejected")) {
    return 1;
  }

  Player player;
  for (const Command& command :
       std::vector<Command>{Move{2, -1}, Damage{30}, Heal{50}, Damage{120}}) {
    Apply(player, command);
  }
  if (!Check(player.x == 2 && player.y == -1 && player.health == 0,
             "variant commands with clamped health")) {
    return 1;
  }
  if (!Check(Throws([&] { Apply(player, Heal{-5}); }),
             "negative amounts are rejected")) {
    return 1;
  }

  if (!Check(AllPositive(1, 2.5, 3L) && !AllPositive(1, 0, 3) && AllPositive(),
             "fold expression")) {
    return 1;
  }

  const auto runs = RunLengthEncode("aaaabbbbbcccc");
  const std::vector<std::pair<char, int>> expected{
      {'a', 4}, {'b', 5}, {'c', 4}};
  if (!Check(runs == expected && RunLengthEncode("").empty(),
             "run-length encoding")) {
    return 1;
  }

  std::cout << "all Week 15 C++17 starter checks passed\n";
  return 0;
}
