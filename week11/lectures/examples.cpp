#include <algorithm>
#include <cstddef>
#include <iostream>
#include <iterator>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// Requires: T is copyable and `left < right` is contextually convertible to
// bool.
template <typename T>
T Maximum(const T& left, const T& right) {
  return left < right ? right : left;
}

// Requires: [first, last) is partitioned by `<` for key (usually sorted
// ascending) and ForwardIt is at least a forward iterator.
template <class ForwardIt, class T>
std::size_t CountEqual(ForwardIt first, ForwardIt last, const T& key) {
  const auto lower = std::lower_bound(first, last, key);
  const auto upper = std::upper_bound(lower, last, key);
  return static_cast<std::size_t>(std::distance(lower, upper));
}

template <class T>
std::optional<std::size_t> FindIndex(const std::vector<T>& values,
                                     const T& key) {
  const auto found = std::find(values.begin(), values.end(), key);
  if (found == values.end()) {
    return std::nullopt;
  }
  return static_cast<std::size_t>(std::distance(values.begin(), found));
}

// Erase-remove: remove_if returns the new logical end; erase changes size.
void EraseNegative(std::vector<int>& values) {
  values.erase(std::remove_if(values.begin(), values.end(),
                              [](int value) { return value < 0; }),
               values.end());
}

// Count with a map, then rank by descending count and ascending spelling.
std::vector<std::pair<std::string, int>> RankWords(
    const std::vector<std::string>& words) {
  std::map<std::string, int> frequency;
  for (const std::string& word : words) {
    ++frequency[word];
  }
  std::vector<std::pair<std::string, int>> ranking{frequency.begin(),
                                                   frequency.end()};
  std::sort(ranking.begin(), ranking.end(),
            [](const auto& left, const auto& right) {
              if (left.second != right.second) {
                return left.second > right.second;
              }
              return left.first < right.first;
            });
  return ranking;
}

int main() {
  std::cout << "max = " << Maximum(3, 8) << ' '
            << Maximum(std::string{"ant"}, std::string{"bee"}) << '\n';

  const std::vector<int> values{1, 2, 2, 2, 5, 8};
  std::cout << "count = " << CountEqual(values.begin(), values.end(), 2)
            << '\n';
  if (const auto index = FindIndex(values, 5)) {
    std::cout << "index = " << *index << '\n';
  }
  if (!FindIndex(values, 7)) {
    std::cout << "7 is absent\n";
  }

  std::vector<int> mixed{3, -1, 4, -5, 9};
  EraseNegative(mixed);
  std::cout << "kept " << mixed.size() << ':';
  for (int value : mixed) {
    std::cout << ' ' << value;
  }
  std::cout << '\n';

  const std::vector<std::string> words{"to", "be", "or", "not",
                                        "to", "be", "to"};
  for (const auto& entry : RankWords(words)) {
    std::cout << entry.first << ':' << entry.second << ' ';
  }
  std::cout << '\n';
}
