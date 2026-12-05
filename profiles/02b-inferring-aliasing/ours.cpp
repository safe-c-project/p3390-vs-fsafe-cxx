// Baxter 02, call #2: f1 with both iterators from vec1 (correct use).
#include <algorithm>
#include <vector>
void f1(std::vector<int>::iterator i, std::vector<int>::iterator j) {
  std::sort(i, j);
}
int main() {
  std::vector<int> vec1, vec2;
  f1(vec1.begin(), vec1.end());
}
