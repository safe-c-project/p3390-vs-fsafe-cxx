// Correct call, refused: the template body hands its parameters to std::sort, and std algorithms take only X.begin(), X.end().
#include <algorithm>
#include <vector>
template <class It> void my_sort(It first, It last) { std::sort(first, last); }
void f(std::vector<int> &v) { my_sort(v.begin(), v.end()); }
