// Baxter 01, f3: vec may or may not alias x; push_back copes with either.
#include <vector>
void f3(std::vector<int>& vec, const int& x) {
  vec.push_back(x);
}
