// Same template, called with both ends of one container: accepted.
#include <vector>
template <class It> int count(It first, It last) { int n = 0; for (; first != last; ++first) ++n; return n; }
int f(std::vector<int> &v) { return count(v.begin(), v.end()); }
