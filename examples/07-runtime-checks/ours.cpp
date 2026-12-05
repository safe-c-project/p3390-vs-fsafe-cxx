// Circle 07: out-of-bounds subscript of a builtin array (Circle panics at run time).
#include <cstddef>

int main() {
  int array[4]{1, 2, 3, 4};
  std::size_t index = 10;
  int x = array[index];
  return x;
}
