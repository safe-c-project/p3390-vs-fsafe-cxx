// Port of broken/self_reference: an object stores a shared borrow of itself in one of its own
// fields.
#include <functional>
#include <optional>
struct X {
  mutable int x{};
  std::optional<std::reference_wrapper<const X>> b;
};
int main() {
  X x{1234, std::nullopt};
  x.b = std::cref(x);
}
