// Port of compile-fail/panic/vector1: subscript one past the end of a vector.
#include <vector>
int main() {
  std::vector<int> xs = {0, 1, 2, 3};
  xs[xs.size()];
}
