// Circle 07 with std::array in place of the builtin array (what our rules ask for).
#include <array>
#include <cstddef>

int main() {
  std::array<int, 4> array{1, 2, 3, 4};
  std::size_t index = 10;
  int x = array[index];
  return x;
}
