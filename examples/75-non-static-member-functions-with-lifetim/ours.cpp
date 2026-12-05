// Circle 75: member functions of a class with a lifetime (Foo/a): self-parameter syntax (supported)
// and ^, const^, rel ref-qualifiers (proposed). C++23 has explicit object parameters and
// & / const & / && ref-qualifiers; Foo binds a lifetime by being a [[gsl::Pointer]] view class.
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>

struct [[gsl::Pointer]] Foo {
  std::string_view v;

  explicit Foo(std::string_view s) : v(s) {}

  // Self parameter syntax.
  void func1(this Foo &self, int x) { self.v.remove_prefix(x); }

  // Abbreviated self parameter: an ordinary non-const member.
  void func2(int x) { v.remove_prefix(x); }

  // Bind a mutable borrow.
  void func3(int x) & { v.remove_prefix(x); }

  // Bind a shared borrow.
  void func4(int x) const & { std::printf("%zu %d\n", v.size(), x); }

  // Bind a consuming object.
  std::string_view func5(int x) && { return v.substr(x); }
};

int main() {
  std::string s = "abcdefgh";
  Foo foo{s};
  foo.func1(1);
  foo.func2(1);
  foo.func3(1);
  foo.func4(4);
  std::string_view r = std::move(foo).func5(1);
  std::printf("%zu\n", r.size());
}
