// Circle 52 (proposed design): int^/_ binds a placeholder lifetime that type traits can see.
// C++ reference types carry no lifetime, so only the unbound half can be written.
#include <type_traits>

// Types are unbound.
static_assert(std::is_same_v<int &, int &> == true);

template <typename T> struct Obj {
  static_assert(std::is_same_v<T, int &>); // #1
};

int main() { Obj<int &> obj2; }
