// Baxter 12 analog: find's result is not bound to the temporary value argument.
#include <algorithm>
#include <vector>
int main() {
  std::vector<int> v{1, 5, 7};
  auto it = std::find(v.begin(), v.end(), 5);
  return it != v.end() ? *it : 0;
}
