// Example 76: swap_vals by moving out of one reference and back in before returning.
#include <string>
#include <utility>

template <typename T> void swap_vals(T &a, T &b) {
  T tmp = std::move(a);
  a = std::move(b);
  b = std::move(tmp);
}

int main() {
  std::string a = "a", b = "b";
  ::swap_vals(a, b);
  return a == "b" && b == "a" ? 0 : 1;
}
