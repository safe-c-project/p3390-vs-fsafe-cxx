// Port of broken/optional_take_if2: as optional_take_if, but the replace happens in a
// conditional expression whose condition borrows the value.
#include <optional>
#include <stdexcept>
#include <utility>
template <class T, class P>
std::optional<T> take_if(std::optional<T>& self, P p) {
  if (self) {
    T& x = *self;
    return p(x) ? std::exchange(self, std::optional<T>{}) : std::optional<T>{};
  }
  return std::nullopt;
}
struct C {
  static bool invoke(int& x) {
    bool b = (x < 4321);
    return b;
  }
};
int main() {
  std::optional<int> opt = 1234;
  auto m_p = take_if(opt, C::invoke);
  if (!m_p.has_value()) throw std::runtime_error("1234");
}
