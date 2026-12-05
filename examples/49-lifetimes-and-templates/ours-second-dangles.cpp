// The same pair, but the view kept past the scope is the one into s2.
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
    f = p.second; // borrows s2
  }
  std::printf("%zu\n", f.size()); // error: s2 is gone
}
