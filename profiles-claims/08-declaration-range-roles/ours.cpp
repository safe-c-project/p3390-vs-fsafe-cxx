// Paper 2.1 f2-like precondition: it must point into v. The body is not visible, so the call is trusted.
#include <vector>
void erase_at(std::vector<int> &v, std::vector<int>::iterator it);
void f(std::vector<int> &v1, std::vector<int> &v2) { erase_at(v1, v2.begin()); }
