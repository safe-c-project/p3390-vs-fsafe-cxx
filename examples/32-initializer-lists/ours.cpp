// Circle 32: std2::initializer_list borrows the backing store (lifetime /a), owns and destroys
// unconsumed elements, and hands them out by relocation. Closest C++: the same class with raw pointers.
#include <array>
#include <cstddef>
#include <cstdio>
#include <memory>
#include <optional>
#include <span>
#include <utility>

#ifndef __SAFE_CXX__
#define __unsafe
#endif

template <class T> class initializer_list {
  // Point to the backing store on the stack.
  T *_cur = nullptr;
  T *_end = nullptr;

public:
  __unsafe explicit initializer_list(std::span<T> data) noexcept
      : _cur(data.data()), _end(data.data() + data.size()) {}

  __unsafe ~initializer_list() { std::destroy(_cur, _end); }

  __unsafe std::optional<T> next() noexcept {
    if (_cur != _end) return std::optional<T>(std::move(*_cur++));
    return std::nullopt;
  }

  std::size_t size() const noexcept { return static_cast<std::size_t>(_end - _cur); }

  // Unchecked: use after moving data out of data().
  __unsafe void advance(std::size_t size) noexcept { _cur += static_cast<std::ptrdiff_t>(size); }
};

int main() {
  std::array<int, 3> store{1, 2, 3};
  initializer_list<int> il{std::span<int>(store)};
  while (std::optional<int> x = il.next()) std::printf("%d\n", *x);
}
