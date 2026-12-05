// Circle 14 without the escape (check that the escape is what admits it): pointer offset, difference and subscript inside unsafe blocks of a safe function.
// Our escape hatch is per function (__unsafe), not per block.
#include <cstddef>

// __unsafe is predefined under -fsafe-cxx; to other compilers it is nothing.
#ifndef __SAFE_CXX__
#define __unsafe
#endif

int func(const int *p) {
  ++p;
  std::ptrdiff_t diff = p - p;
  int x = p[4];
  if (x == 1) return p[5];
  return x + (int)diff;
}
