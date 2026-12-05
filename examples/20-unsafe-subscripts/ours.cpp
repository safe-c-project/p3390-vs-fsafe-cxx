// Circle 20: `[i; unsafe]` skips the bounds check on one subscript.
// Our escape is per function: inside an __unsafe function, data()[i] is an unchecked access.
#include <array>
#include <cstddef>
#include <cstdio>
#include <span>
#include <vector>

#ifndef __SAFE_CXX__
#define __unsafe
#endif

__unsafe void subscript_array(std::array<int, 10> array, std::size_t i, std::size_t j) {
  array.data()[i] += array.data()[j];
}

__unsafe void subscript_slice(std::span<int> slice, std::size_t i, std::size_t j) {
  slice.data()[i] += slice.data()[j];
}

__unsafe void subscript_vector(std::vector<int> vec, std::size_t i, std::size_t j) {
  vec.data()[i] += vec.data()[j];
}

int main() {
  std::array<int, 10> a{};
  std::vector<int> v{1, 2, 3};
  subscript_array(a, 1, 2);
  subscript_slice(v, 0, 1);
  subscript_vector(v, 0, 1);
  std::printf("%d\n", v[0]);
}
