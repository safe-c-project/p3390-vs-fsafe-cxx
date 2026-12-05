// Circle 11: types that differ only in their safe-specifier compare different.
// Closest C++: __unsafe is not part of the type, so a checked and an unchecked function have the same type.
#include <type_traits>

#ifndef __SAFE_CXX__
#define __unsafe
#endif

void checked(int) {}
__unsafe void unchecked(int) {}

static_assert(std::is_same_v<decltype(checked), decltype(unchecked)>);

int main() {}
