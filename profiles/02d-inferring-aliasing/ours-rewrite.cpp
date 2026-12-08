// Baxter 02, call #4, rewritten: the element is copied before the call, so no argument aliases the mutable one.
#include <vector>
void f3(std::vector<int>& vec, const int& x) {
  vec.push_back(x);
}
int main() {
  std::vector<int> vec1{1, 2, 3}, vec2;
  int x = vec1[2];
  f3(vec1, x);
}
