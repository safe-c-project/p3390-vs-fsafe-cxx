// Baxter 02, call #3: f2(vec1, vec1[2]) writes through x after push_back may reallocate.
#include <vector>
void f2(std::vector<int>& vec, int& x) {
  vec.push_back(5);
  x = 6;
}
int main() {
  std::vector<int> vec1{1, 2, 3}, vec2;
  f2(vec1, vec1[2]);
}
