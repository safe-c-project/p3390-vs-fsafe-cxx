// Example 54: const and non-const overloads of a member returning a reference; plain call on a local.
#include <utility>
struct Obj {
  int v = 0;
  const int &func() const { return v; } // #1
  int &func() { return v; }             // #2
};

int func(Obj obj) {
  int a = obj.func();      // ISO C++ picks #2
  int b = std::as_const(obj).func(); // explicitly #1
  obj.func() = 3;          // explicit mutation through #2
  return a + b + obj.func();
}

int main() { return func(Obj{}) == 3 ? 0 : 1; }
