// Baxter 02, call #2, rewritten: f1 takes the whole container, so both ends come from one object.
#include <algorithm>
#include <vector>
void f1(std::vector<int>& v) {
  std::sort(v.begin(), v.end());
}
int main() {
  std::vector<int> vec1, vec2;
  f1(vec1);
}
