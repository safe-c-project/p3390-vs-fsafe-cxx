// Circle 04: std2::optional as a choice type with ok_or, expect, unwrap.
// Closest C++: free functions over std::optional; hardened libc++ traps on a bad *o at run time.
#include <cstdio>
#include <cstdlib>
#include <expected>
#include <optional>
#include <string>
#include <utility>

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
  std::optional<std::string> some = std::string("hi");
  std::optional<std::string> none;
  std::expected<std::string, int> r = ok_or(none, 7);
  std::printf("%s %d\n", unwrap(some).c_str(), r.error());
}
