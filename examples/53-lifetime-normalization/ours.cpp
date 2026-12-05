// Circle 53: func/(where T1:static, T2:T3) constrains the lifetimes inside type arguments.
// We have no outlives-constraints on type parameters; the closest declaration drops them.
#include <string_view>

template <typename T1, typename T2, typename T3> void func(T1 x, T2 y, T3 z);

int main() { auto fp = &func<int &, const std::string_view &, double>; }
