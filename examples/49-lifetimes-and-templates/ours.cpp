// Pair<T0+, T1+> with string_view members: each view has its own lifetime.
#include <cstdio>
#include <string>
#include <string_view>

struct [[clang::lifetime_params(a, b)]] Pair {
  [[clang::lifetime(a)]] std::string_view first;
  [[clang::lifetime(b)]] std::string_view second;
  [[clang::lifetimes(a = x, b = y)]] Pair(std::string_view x, std::string_view y)
      : first(x), second(y) {}
};

int main() {
  std::string s1 = "first";
  std::string_view f;
  {
    std::string s2 = "second";
    Pair p(s1, s2);
    std::printf("%zu %zu\n", p.first.size(), p.second.size());
    f = p.first; // borrows s1 only
  } // s2 dies here; f does not depend on it
  std::printf("%zu\n", f.size());
}
