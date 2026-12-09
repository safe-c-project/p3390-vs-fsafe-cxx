// Two arguments may not overlap if either can be written (the example from the r/cpp thread).
#include <vector>

void f(int& x, std::vector<int>& vec) { vec.push_back(x); }

int main() {
  std::vector<int> vec{1};
  f(vec[0], vec);  // ERROR: vec[0] overlaps the mutable vec
  return 0;
}
