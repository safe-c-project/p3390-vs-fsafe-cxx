// A borrow into a container ends when anything may change the container.
#include <vector>

void grow(std::vector<int>& v) { v.push_back(4); }

int main() {
  std::vector<int> v{1, 2, 3};
  const int& first = v[0];  // ERROR: first is used (below) after grow(v)
  grow(v);         // non-const reference to v: may reallocate
  return first;    // the use
}
