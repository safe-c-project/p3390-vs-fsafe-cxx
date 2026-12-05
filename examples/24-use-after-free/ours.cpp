// Circle 24: basic_string_view/(a) is tied to the string it views; basic_string::str() and the
// conversion operator return a view of self. Here the view is a [[gsl::Pointer]] class.
#include <cstdio>
#include <span>
#include <string>
#include <utility>

class [[gsl::Pointer]] my_string_view {
  std::span<const char> p_;

public:
  explicit my_string_view(std::span<const char> str) noexcept : p_(str) {}
  std::size_t size() const { return p_.size(); }
  char operator[](std::size_t i) const { return p_[i]; }
};

class my_string {
  std::string s_{};

public:
  explicit my_string(std::string s) : s_(std::move(s)) {}
  my_string_view str() const { return my_string_view(std::span<const char>(s_)); }
  operator my_string_view() const { return str(); }
};

int main() {
  my_string s("Hello");
  my_string_view sv = s;
  std::printf("%zu %c\n", sv.size(), sv[0]);
}
