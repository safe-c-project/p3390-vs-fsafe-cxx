// Baxter 10: opaque user sort called with vec1.begin(), vec1.end(); Circle needs an unsafe block for this.
#include <vector>
void sort(std::vector<int>::iterator begin, std::vector<int>::iterator end);
void func(std::vector<int> vec1, std::vector<int> vec2) {
  sort(vec1.begin(), vec1.end());
}
