// Baxter 01, f2: vec must not alias x (push_back may invalidate x).
#include <vector>
void f2(std::vector<int>& vec, int& x) {
  vec.push_back(5);
  x = 6;
}
