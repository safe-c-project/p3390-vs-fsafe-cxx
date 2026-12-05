// Baxter 10: opaque user sort (no safe specifier, body elsewhere) called with mismatched iterators.
#include <vector>
void sort(std::vector<int>::iterator begin, std::vector<int>::iterator end);
void func(std::vector<int> vec1, std::vector<int> vec2) {
  sort(vec1.begin(), vec2.end());
}
