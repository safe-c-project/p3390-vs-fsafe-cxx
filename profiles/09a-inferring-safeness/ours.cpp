// Baxter 09 #1: sort over one container (correct call).
#include <algorithm>
#include <vector>
void func(std::vector<int> vec1, std::vector<int> vec2) {
  std::sort(vec1.begin(), vec1.end());
}
