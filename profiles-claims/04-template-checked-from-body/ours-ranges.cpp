// The same wrapper over the whole container: accepted.
#include <algorithm>
#include <vector>
template <class R> void my_sort(R &r) { std::ranges::sort(r); }
void f(std::vector<int> &v) { my_sort(v); }
