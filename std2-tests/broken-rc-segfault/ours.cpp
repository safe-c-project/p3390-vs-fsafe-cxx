// Port of broken/rc_segfault: a reference-counted holder of a mutable borrow outlives the
// borrowed local, but is only dropped after that (drop_only). rc -> std::shared_ptr; atomicity
// plays no part in this test.
#include <functional>
#include <memory>
#include <stdexcept>
void drop_only() {
  {
    std::shared_ptr<std::reference_wrapper<int>> p;
    {
      int x = 1234;
      p = std::make_shared<std::reference_wrapper<int>>(x);
      if (p->get() != 1234) throw std::runtime_error("unequal values");
    }
  }
}
int main() { drop_only(); }
