// Port of compile-fail/arc1: assign an int to a shared pointer (Circle: arc ctor from T is explicit).
#include <memory>
int main() {
  std::shared_ptr<int> p = std::make_shared<int>(1337);
  p = 7331;
}
