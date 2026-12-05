// Baxter 12 analog: all_of with first/last from different containers (precondition broken).
#include <algorithm>
#include <vector>
int main() {
  std::vector<int> v1{1}, v2{2};
  return std::all_of(v1.begin(), v2.end(), [](int x) { return x > 0; });
}
