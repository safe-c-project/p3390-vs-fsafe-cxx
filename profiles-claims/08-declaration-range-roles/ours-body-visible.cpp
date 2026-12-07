// The same erase_at with its body in a checked file: refused inside the body.
#include <vector>
void erase_at(std::vector<int> &v, std::vector<int>::iterator it) { v.erase(it); }
void f(std::vector<int> &v1, std::vector<int> &v2) { erase_at(v1, v2.begin()); }
