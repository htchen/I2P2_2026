// Week 15 complete examples that need C++20.
// Compile with: c++ -std=c++20 -Wall -Wextra -Wpedantic examples_cpp20.cpp

#include <algorithm>
#include <cctype>
#include <concepts>
#include <format>
#include <iostream>
#include <ranges>
#include <string>
#include <string_view>
#include <vector>

// ---------------------------------------------------------------------------
// 1. Ranges: lazy views composed with the pipe operator.
// ---------------------------------------------------------------------------

constexpr bool IsPrime(int value) {
  if (value < 2) {
    return false;
  }
  for (int divisor = 2; divisor <= value / divisor; ++divisor) {
    if (value % divisor == 0) {
      return false;
    }
  }
  return true;
}

// ---------------------------------------------------------------------------
// 2. Concepts: named requirements on template arguments.
// ---------------------------------------------------------------------------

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

struct Money {
  long long cents;
  Money operator+(const Money& other) const {
    return {cents + other.cents};
  }
};

struct Point {
  int x;
  int y;
};  // no operator+, so Point is not Addable

static_assert(Addable<int>);
static_assert(Addable<std::string>);
static_assert(Addable<Money>);
static_assert(!Addable<Point>);

// ---------------------------------------------------------------------------
// 3. std::format with a user-defined formatter.
// ---------------------------------------------------------------------------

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
  // 1. Ranges.
  std::cout << "primes:";
  for (const int prime : std::views::iota(1'000'000) |
                             std::views::filter(IsPrime) |
                             std::views::take(5)) {
    std::cout << ' ' << prime;
  }
  std::cout << '\n';

  const auto twice_square_minus_one =
      std::views::transform([](int n) { return 2 * n * n - 1; }) |
      std::views::filter(IsPrime);
  const std::vector<int> nums{17, 5, 41};
  for (const int value : nums | twice_square_minus_one) {
    std::cout << value << ' ';
  }
  std::cout << '\n';

  const std::string_view text{"I am the master of my fate"};
  for (const auto word : text | std::views::split(' ')) {
    std::string upper;
    for (const char c : word) {
      upper.push_back(
          static_cast<char>(std::toupper(static_cast<unsigned char>(c))));
    }
    std::cout << '(' << upper << ')';
  }
  std::cout << '\n';

  std::vector<int> scores{70, 95, 88, 92};
  std::ranges::sort(scores);  // no begin/end pair needed
  std::cout << "sorted: " << scores.front() << ".." << scores.back() << '\n';

  // 2. Concepts.
  std::cout << SumAll<int>({1, 2, 3}, 0) << ' '
            << SumAll<std::string>({"a", "b"}, "") << ' '
            << SumAll<Money>({{150}, {275}}, {0}).cents << '\n';

  // 3. std::format.
  const Point point{10, 20};
  std::cout << std::format("{} / {:j} / {:>6.2f}|", point, point, 3.14159)
            << '\n';
}
