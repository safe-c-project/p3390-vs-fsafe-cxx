// Paper 2.3: sort's first precondition, both iterators from one container.
#include <algorithm>
#include <vector>
void f(std::vector<int> &v1, std::vector<int> &v2) { std::sort(v1.begin(), v2.end()); }
