// Week 15 starter for Hour 3 (C++20).
// Compile: c++ -std=c++20 -Wall -Wextra -Wpedantic week15_cpp20_starter.cpp

#include <concepts>
#include <format>
#include <iostream>
#include <ranges>
#include <string>
#include <vector>

// TODO: require that a + b compiles for two const T& values and converts to T,
// and that T{} creates an identity value. Replace `true` below.
template <class T>
concept Summable = true;

// Sums the values, starting from T{}.
template <Summable T>
T Total(const std::vector<T>& values) {
  // TODO: add every value to T{} and return the total.
  (void)values;
  return T{};
}

// Returns the squares of the even values, in order, using a views pipeline
// (filter, then transform) copied into a vector.
std::vector<int> EvenSquares(const std::vector<int>& values) {
  // TODO: build the pipeline and copy its elements into the result.
  (void)values;
  return {};
}

struct Money {
  long long cents;
  Money operator+(const Money& other) const {
    return {cents + other.cents};
  }
};

// TODO: specialize std::formatter<Money> so that std::format("{}", Money{150})
// produces "$1.50" and Money{-5} produces "-$0.05". Reject any format
// specifier other than an empty one.

static bool Check(bool condition, const char* message) {
  if (!condition) {
    std::cerr << "check failed: " << message << '\n';
    return false;
  }
  return true;
}

struct NoPlus {};

int main() {
  static_assert(Summable<int>);
  static_assert(Summable<std::string>);
  static_assert(Summable<Money>);
  // Uncomment after defining the concept; it must hold.
  // static_assert(!Summable<NoPlus>);

  if (!Check(Total(std::vector<int>{1, 2, 3}) == 6 &&
                 Total(std::vector<std::string>{"a", "b"}) == "ab" &&
                 Total(std::vector<Money>{{150}, {275}}).cents == 425,
             "concept-constrained total")) {
    return 1;
  }

  const std::vector<int> expected{4, 16, 36};
  if (!Check(EvenSquares({1, 2, 3, 4, 5, 6}) == expected &&
                 EvenSquares({}).empty(),
             "range pipeline")) {
    return 1;
  }

  // Uncomment after writing the formatter.
  // if (!Check(std::format("{} {}", Money{150}, Money{-5}) == "$1.50 -$0.05",
  //            "Money formatter")) {
  //   return 1;
  // }

  std::cout << "all Week 15 C++20 starter checks passed\n";
  return 0;
}
