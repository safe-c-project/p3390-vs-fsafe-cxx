// Port of broken/optional_take_if: take_if borrows the optional's value for the predicate, then
// replaces the optional when the predicate says so (if/else form of the source's inner match).
#include <optional>
#include <stdexcept>
#include <utility>
template <class T, class P>
std::optional<T> take_if(std::optional<T>& self, P p) {
  if (self) {
    T& x = *self;
    if (p(x))
      return std::exchange(self, std::optional<T>{});
    return std::nullopt;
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
