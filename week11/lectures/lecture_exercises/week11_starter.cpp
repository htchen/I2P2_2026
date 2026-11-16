#include <algorithm>
#include <cstddef>
#include <iostream>
#include <iterator>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// Exercise 1. Requires: T is copyable and `left < right` is usable as a
// condition. Return the larger value; return `left` when they are equivalent.
template <typename T>
T Maximum(const T& left, const T& right) {
  // TODO: implement with the conditional operator and no extra requirements.
  (void)right;
  return left;
}

// Exercise 2. Requires a sorted half-open range and at least forward iterators.
template <class ForwardIt, class T>
std::size_t CountEqual(ForwardIt first, ForwardIt last, const T& key) {
  // TODO: use lower_bound/upper_bound on the sorted half-open range.
  (void)first;
  (void)last;
  (void)key;
  return 0;
}

// Exercise 3. Return absence instead of a magic index.
template <class T>
std::optional<std::size_t> FindIndex(const std::vector<T>& values,
                                     const T& key) {
  // TODO: use std::find and std::distance; return std::nullopt when absent.
  (void)values;
  (void)key;
  return std::nullopt;
}

// Exercise 4. Remove every negative value with the erase-remove pattern.
void EraseNegative(std::vector<int>& values) {
  // TODO: combine std::remove_if and vector::erase.
  (void)values;
}

// Exercise 5. Count words with a map, then rank by descending count and
// ascending spelling.
std::vector<std::pair<std::string, int>> RankWords(
    const std::vector<std::string>& words) {
  // TODO: count with ++frequency[word], copy to a vector, and sort with a
  // comparator that breaks equal counts by spelling.
  (void)words;
  return {};
}

static bool Check(bool condition, const char* message) {
  if (!condition) {
    std::cerr << "check failed: " << message << '\n';
    return false;
  }
  return true;
}

int main() {
  if (!Check(Maximum(3, 8) == 8, "Maximum int") ||
      !Check(Maximum(std::string{"ant"}, std::string{"bee"}) == "bee",
             "Maximum string")) {
    return 1;
  }

  const std::vector<int> sorted{1, 2, 2, 2, 5, 8};
  if (!Check(CountEqual(sorted.begin(), sorted.end(), 2) == 3,
             "CountEqual finds duplicate range") ||
      !Check(CountEqual(sorted.begin(), sorted.end(), 4) == 0,
             "CountEqual handles a missing key") ||
      !Check(CountEqual(sorted.begin(), sorted.begin(), 2) == 0,
             "CountEqual handles an empty range")) {
    return 1;
  }

  const auto found = FindIndex(sorted, 5);
  const auto zero = FindIndex(sorted, 1);
  const auto missing = FindIndex(sorted, 7);
  if (!Check(found && *found == 4, "FindIndex present branch") ||
      !Check(zero && *zero == 0, "FindIndex distinguishes index zero") ||
      !Check(!missing, "FindIndex absent branch")) {
    return 1;
  }

  std::vector<int> mixed{3, -1, 4, -5, 9};
  EraseNegative(mixed);
  if (!Check(mixed == std::vector<int>({3, 4, 9}), "EraseNegative")) {
    return 1;
  }

  const auto ranking = RankWords({"to", "be", "or", "not", "to", "be", "to"});
  if (!Check(ranking.size() == 4 && ranking[0].first == "to" &&
                 ranking[0].second == 3 && ranking[2].first == "not",
             "RankWords orders ties by spelling")) {
    return 1;
  }
  std::cout << "all Week 11 starter checks passed\n";
  return 0;
}
