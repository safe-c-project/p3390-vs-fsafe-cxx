// Body not visible, the two iterators are not adjacent parameters: still paired by type.
#include <vector>
void fill_n_until(std::vector<int>::iterator first, int value, std::vector<int>::iterator last);
void f(std::vector<int> &v1, std::vector<int> &v2) { fill_n_until(v1.begin(), 7, v2.end()); }
