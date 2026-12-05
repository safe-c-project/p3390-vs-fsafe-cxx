// Baxter 16, second call: two mutable borrows of vec live at once; Circle rejects.
// Circle's f3 still takes const int^; the plain C++ form of "mut" arguments is int&.
#include <vector>
void f3(int& x, int& y) {}
int main() {
  std::vector<int> vec{1, 2};
  f3(vec[0], vec[1]);
}
