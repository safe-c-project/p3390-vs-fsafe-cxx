// Baxter 02, call #4: f3(vec1, vec1[2]); push_back(const T&) handles the alias.
#include <vector>
void f3(std::vector<int>& vec, const int& x) {
  vec.push_back(x);
}
int main() {
  std::vector<int> vec1{1, 2, 3}, vec2;
  f3(vec1, vec1[2]);
}
