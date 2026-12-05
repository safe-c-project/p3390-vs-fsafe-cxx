// Circle 63: std2::expected and std2::optional as choice types whose member functions match on self.
// Closest C++: std::expected and std::optional with free functions for unwrap, ok_or and expect.
#include <cstdio>
#include <cstdlib>
#include <expected>
#include <optional>
#include <string>
#include <utility>

template <class T, class E> T unwrap(std::expected<T, E> e) {
  if (!e) {
    std::puts("expected is err");
    std::abort();
  }
  return std::move(*e);
}

template <class T, class E> std::expected<T, E> ok_or(std::optional<T> o, E e) {
  if (o) return std::move(*o);
  return std::unexpected(std::move(e));
}

template <class T> T expect(std::optional<T> o, const std::string &msg) {
  if (!o) {
    std::puts(msg.c_str());
    std::abort();
  }
  return std::move(*o);
}

template <class T> T unwrap(std::optional<T> o) { return expect(std::move(o), "optional is none"); }

int main() {
  std::optional<int> some = 5;
  std::expected<int, std::string> r = ok_or(some, std::string("none"));
  std::printf("%d %d\n", unwrap(r), unwrap(some));
}
