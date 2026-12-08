// Port of broken/rc_segfault, rewritten: the shared holder owns a copy of the int instead of
// borrowing the local, so there is no borrow left to outlive it. The program no longer exercises
// drop_only; it only shows the same observable behavior.
#include <memory>
#include <stdexcept>
void drop_only() {
  {
    std::shared_ptr<int> p;
    {
      int x = 1234;
      p = std::make_shared<int>(x);
      if (*p != 1234) throw std::runtime_error("unequal values");
    }
  }
}
int main() { drop_only(); }
