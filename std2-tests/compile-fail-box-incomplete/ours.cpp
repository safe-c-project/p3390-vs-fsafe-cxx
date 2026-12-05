// Port of compile-fail/box_incomplete: an owning pointer to an incomplete type is destroyed.
#include <memory>
struct incomplete;
std::unique_ptr<incomplete> make_incomplete();
void tester() {
  auto p = make_incomplete();
}
int main() {}
