// Paper 2.3: a user template that walks an iterator pair by hand. The call is checked against what the body does with the pair.
#include <vector>
template <class It> int count(It first, It last) { int n = 0; for (; first != last; ++first) ++n; return n; }
int f(std::vector<int> &v1, std::vector<int> &v2) { return count(v1.begin(), v2.end()); }
