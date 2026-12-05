// Circle 49: Pair<T0+, T1+> invents a template lifetime parameter for each view it holds,
// so Pair<string_view, string_view> is a lifetime binder.
#include <cstdio>
#include <string>
#include <string_view>

template <typename T0, typename T1> struct Pair {
  T0 first;
  T1 second;
};

int main() {
  std::string a = "a", b = "b";
  Pair<std::string_view, std::string_view> p{a, b};
  std::printf("%zu\n", p.first.size() + p.second.size());
}
