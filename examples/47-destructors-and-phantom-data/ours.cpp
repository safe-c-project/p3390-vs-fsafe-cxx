// Example 47 (DropOnly=false case): a container whose user destructor reads its elements
// is destroyed while holding a borrow to an out-of-scope local.
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

template <typename T> struct Vec {
  std::vector<T> v;
  void push(T rhs) { v.push_back(rhs); }
  // Not drop-only: the destructor uses T (reads through the borrow).
  ~Vec() {
    for (const auto &e : v)
      std::printf("%.*s\n", static_cast<int>(e.size()), e.data());
  }
};

int main() {
  Vec<std::string_view> vec{};
  {
    std::string x = "a string too long for the small-string buffer";
    vec.push(x);
  }
  // vec's destructor reads the dangling borrow when it goes out of scope.
}
