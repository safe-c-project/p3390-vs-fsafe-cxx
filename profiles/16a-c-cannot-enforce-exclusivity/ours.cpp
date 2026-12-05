// Baxter 16, first call: shared borrows of two elements; Circle accepts.
#include <vector>
void f3(const int& x, const int& y) {}
int main() {
  std::vector<int> vec{1, 2};
  f3(vec[0], vec[1]);
}
