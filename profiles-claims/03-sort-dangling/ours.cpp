// Paper 2.3: sort's third precondition, the iterators may not dangle.
#include <algorithm>
#include <vector>
void f(std::vector<int> &v) {
  auto first = v.begin();
  auto last = v.end();
  v.push_back(1); // may reallocate: first and last dangle
  std::sort(first, last);
}
