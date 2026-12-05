// Baxter 15: two non-const operator[] calls feed const int& params; safe.
#include <vector>
void f1(const int& x, const int& y) {}
void f2(std::vector<int> vec) {
  f1(vec[0], vec[1]);
}
int main() { f2({1, 2}); }
