// Port of optional_test: std2::optional -> std::optional, ok_or -> a hand-built std::expected,
// expect/unwrap -> value(), take -> std::exchange with nullopt, take_if -> a free function (std
// has no take_if; same body as broken/optional_take_if), box -> std::unique_ptr.
#include <expected>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>
template <class T, class U>
void assert_eq(const T& t, const U& u) { if (!(t == u)) throw std::runtime_error("unequal values"); }
void assert_true(bool b) { if (!b) throw std::runtime_error("failed boolean assertion"); }
class error_code {
public:
  error_code() = default;
};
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
void optional_accessors() {
  {
    std::optional<int> mx = -1;
    std::expected<int, error_code> mx2 =
        mx ? std::expected<int, error_code>(*mx) : std::unexpected(error_code{});
    assert_eq(mx2.value(), -1);
  }
  {
    std::optional<int> mx = -1;
    assert_eq(mx.value(), -1);
  }
  {
    std::vector<int> xs{1, 2, 3, 4};
    std::optional<std::vector<int>> mp = std::move(xs);
    std::vector<int> ys{4, 3, 2, 1, 1, 2, 3, 4};
    mp = std::move(ys);
    assert_eq(std::move(mp).value().size(), 8u);
  }
  {
    std::optional<std::unique_ptr<int>> mp = std::make_unique<int>(1234);
    mp = std::make_unique<int>(4321);
    assert_eq(*std::move(mp).value(), 4321);
  }
}
void take() {
  {
    std::optional<std::unique_ptr<int>> opt = std::make_unique<int>(1234);
    auto m_p = std::exchange(opt, std::nullopt);
    assert_true(m_p.has_value());
    assert_true(!opt.has_value());
  }
  {
    std::optional<std::unique_ptr<int>> opt = std::nullopt;
    auto m_p = std::exchange(opt, std::nullopt);
    assert_true(!m_p.has_value());
    assert_true(!opt.has_value());
  }
  struct C {
    static bool invoke(int& x) {
      bool b = (x < 4321);
      return b;
    }
  };
  {
    std::optional<int> opt = 1234;
    auto m_p = take_if(opt, C::invoke);
    assert_true(m_p.has_value());
    assert_true(!opt.has_value());
  }
  {
    std::optional<int> opt = 43211234;
    auto m_p = take_if(opt, C::invoke);
    assert_true(!m_p.has_value());
    assert_true(opt.has_value());
  }
  {
    std::optional<int> opt = std::nullopt;
    auto m_p = take_if(opt, C::invoke);
    assert_true(!m_p.has_value());
    assert_true(!opt.has_value());
  }
}
int main() {
  // optional_accessors(); is commented out in the source too.
  take();
}
