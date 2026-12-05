// Baxter 09 #2: sort with iterators from two containers (out of contract).
#include <algorithm>
#include <vector>
void func(std::vector<int> vec1, std::vector<int> vec2) {
  std::sort(vec1.begin(), vec2.end());
}
