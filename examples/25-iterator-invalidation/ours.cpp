// Circle 25 (same program as 01): push_back inside range-for over the same vector (iterator invalidation).
#include <cstdio>
#include <vector>

int main() {
  std::vector<int> vec{11, 15, 20};
  for (int x : vec) {
    if (x % 2)
      vec.push_back(x);
    std::printf("%d\n", x);
  }
}
