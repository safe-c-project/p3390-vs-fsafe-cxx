// Port of compile-fail/box1: assign an int to the inner box (Circle: box ctor from T is explicit).
#include <memory>
int main() {
  std::unique_ptr<std::unique_ptr<int>> p =
      std::make_unique<std::unique_ptr<int>>(std::make_unique<int>(1337));
  *p = 7331;
}
