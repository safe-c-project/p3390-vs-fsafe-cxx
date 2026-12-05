// Circle 12: a function pointer conversion may drop `safe` but never add it.
// Closest C++: a pointer to an __unsafe function converts to the same pointer type as a checked one.
#include <cstdio>
#include <type_traits>

#ifndef __SAFE_CXX__
#define __unsafe
#endif

using F1 = void(int);
using F3 = void(int) noexcept;

__unsafe void unchecked(int x) { std::printf("%d\n", x); }

// Only the noexcept half of Circle's asserts can be written.
static_assert(std::is_convertible_v<F3 *, F1 *>);
static_assert(!std::is_convertible_v<F1 *, F3 *>);

int main() {
  F1 *fp = unchecked; // Circle refuses adding `safe`; here there is nothing to add
  fp(1);
}
