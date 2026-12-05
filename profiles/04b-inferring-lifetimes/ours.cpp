// Baxter 04, f5: result bound to both x and y.
#include <algorithm>
const int& f5(const int& x, const int& y) {
  return std::min(x, y);
}
