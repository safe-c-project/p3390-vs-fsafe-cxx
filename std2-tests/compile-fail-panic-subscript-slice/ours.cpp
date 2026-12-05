// Port of compile-fail/panic/subscript_slice: out-of-bounds subscript of a slice made from an
// array (std::span). The array is a std::array: a span over a C array is refused before the
// subscript is reached, and the C array subscript itself is covered by subscript_array.
#include <array>
#include <cstddef>
#include <span>
int main() {
  std::array<int, 4> array{};
  std::span<int> slice = array;
  static_assert(2 * sizeof(void*) == sizeof slice);
  std::size_t index = 10;
  int x = slice[index];
  (void)x;
}
