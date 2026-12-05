// Baxter 05, r5: f5 returns a reference to an expired temporary; use after free.
#include <algorithm>
const int& f5(const int& x, const int& y) {
  return std::min(x, y);
}
int main() {
  const int& r5 = f5(50, 51);
  int y = r5;
  return y;
}
