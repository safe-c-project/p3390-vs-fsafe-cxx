// Port of compile-fail/panic/subscript_array: out-of-bounds subscript of a built-in array.
#include <cstddef>
int main() {
  int array[4]{};
  std::size_t index = 10;
  int x = array[index];
  (void)x;
}
