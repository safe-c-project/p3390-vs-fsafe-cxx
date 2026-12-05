// Baxter 01, f1: i and j must point into the same container.
#include <algorithm>
#include <vector>
void f1(std::vector<int>::iterator i, std::vector<int>::iterator j) {
  std::sort(i, j);
}
