// Circle 48: lifetime parameterizations and outlives-constraints are part of a function type,
// so F1 != F2 and F2 != F4. Without lifetimes in the type, all five are the same type.
#include <type_traits>

using F1 = void(int &, int &);
using F2 = void(int &, int &);
using F3 = void(int &, int &);
using F4 = void(int &, int &);
using F5 = void(int &, int &);

static_assert(std::is_same_v<F2, F3>);
static_assert(std::is_same_v<F1, F2>); // Circle: F1 != F2
static_assert(std::is_same_v<F4, F5>);
static_assert(std::is_same_v<F2, F4>); // Circle: F2 != F4

int main() {}
