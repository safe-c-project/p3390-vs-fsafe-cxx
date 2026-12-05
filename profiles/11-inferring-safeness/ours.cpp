// Baxter 11: std::sort(v1.end(), v2.end()); heap corruption at run time.
#include <memory>
#include <vector>
#include <algorithm>
int main() {
  std::vector<int> v1, v2;
  v1.push_back(1);
  v2.push_back(2);
  std::sort(v1.end(), v2.end());
}
