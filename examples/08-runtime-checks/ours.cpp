// Circle 08: out-of-bounds vector subscript (Circle panics at run time).
#include <cstddef>
#include <vector>

int main() {
  std::vector<int> vec{1, 2, 3, 4};
  std::size_t index = 10;
  int x = vec[index];
  return x;
}
