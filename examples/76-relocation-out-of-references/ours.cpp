// Example 76: swap by moving out of one reference and back in before returning.
#include <string>
#include <utility>

template <typename T> void swap(T &a, T &b) {
  T tmp = std::move(a);
  a = std::move(b);
  b = std::move(tmp);
}

int main() {
  std::string a = "a", b = "b";
  ::swap(a, b);
  return a == "b" && b == "a" ? 0 : 1;
}
