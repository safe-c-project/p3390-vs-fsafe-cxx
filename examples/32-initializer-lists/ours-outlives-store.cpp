// Circle 32: std2::initializer_list borrows the backing store (lifetime /a), owns and destroys
// unconsumed elements, and hands them out by relocation. C++: the same lifetime parameter on the
// class, a span over the store, and elements moved out (the store keeps ownership).
#include <array>
#include <cstddef>
#include <cstdio>
#include <optional>
#include <span>
#include <utility>
template <class T> class [[clang::lifetime_params(a)]] initializer_list {
  [[clang::lifetime(a)]] std::span<T> data_;
  std::size_t cur_ = 0;

public:
  [[clang::lifetimes(a = data)]] explicit initializer_list(std::span<T> data) noexcept : data_(data) {}

  std::optional<T> next() noexcept {
    if (cur_ == data_.size()) return std::nullopt;
    return std::optional<T>(std::move(data_[cur_++]));
  }

  std::size_t size() const noexcept { return data_.size() - cur_; }
};

// The list outlives its backing store.
initializer_list<int> leak() {
  std::array<int, 3> store{1, 2, 3};
  return initializer_list<int>{std::span<int>(store)};
}

int main() { leak().next(); }
