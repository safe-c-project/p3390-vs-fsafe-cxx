// Circle 40: a class template that binds a lifetime, class basic_string_view/(a).
// Here a class that borrows is marked [[gsl::Pointer]]; the checker gives it the lifetime of its source.
#include <cstdio>
#include <span>
#include <string>

template <typename char_type> class [[gsl::Pointer]] basic_string_view {
  std::span<const char_type> p_;

public:
  explicit basic_string_view(std::span<const char_type> p) : p_(p) {}
  std::size_t size() const { return p_.size(); }
};

int main() {
  std::string s = "hello";
  basic_string_view<char> v(s);
  std::printf("%zu\n", v.size());
}
