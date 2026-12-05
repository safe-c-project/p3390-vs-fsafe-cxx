// Port of box_test: box -> std::unique_ptr; std2::unique_ptr (optional<box>) -> a nullable
// std::unique_ptr. The sizeof niche check has no std analog and is dropped.
#include <memory>
#include <stdexcept>
template <class T, class U>
void assert_eq(const T& t, const U& u) { if (!(t == u)) throw std::runtime_error("unequal values"); }
void box_constructor() {
  {
    std::unique_ptr<int> p = std::make_unique<int>(1337);
    assert_eq(*p, 1337);
    int& x = *p;
    x = 7331;
    assert_eq(*p, 7331);
  }
  {
    std::unique_ptr<std::unique_ptr<int>> p =
        std::make_unique<std::unique_ptr<int>>(std::make_unique<int>(1337));
    assert_eq(**p, 1337);
  }
}
void unique_ptr_constructor() {
  std::unique_ptr<int> p = std::make_unique<int>(1337);
  int x = p ? *p : 7331;
  assert_eq(x, 1337);
}
int main() {
  box_constructor();
  unique_ptr_constructor();
}
