// Paper 2.3: sort's second precondition, first must not come after last.
#include <algorithm>
#include <vector>
void f(std::vector<int> &v) { std::sort(v.end(), v.begin()); }
