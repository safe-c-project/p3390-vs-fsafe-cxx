// Paper 2.3: sort with both ends from one container is accepted.
#include <algorithm>
#include <vector>
void f(std::vector<int> &v) { std::sort(v.begin(), v.end()); }
