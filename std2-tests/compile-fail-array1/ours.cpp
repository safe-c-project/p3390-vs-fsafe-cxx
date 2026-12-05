// Port of compile-fail/array1: a vector holds shared borrows of i and j; i is written while
// a borrow taken out of the vector is still used.
#include <functional>
#include <vector>
int main() {
  int i = 0;
  int j = 1;
  std::vector<std::reference_wrapper<const int>> v{std::cref(i), std::cref(j)};
  const int& bi = v[0];
  i = 1;
  int x = bi;
  (void)x;
}
