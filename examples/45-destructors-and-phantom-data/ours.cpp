// Example 45: a vector of borrows outlives the borrowed local, then is only destroyed (never read).
// std::string_view stands in for std2's const int^ (std::reference_wrapper and &x are refused for other reasons).
#include <string>
#include <string_view>
#include <vector>

int main() {
  std::vector<std::string_view> vec{};
  {
    std::string x = "a string too long for the small-string buffer";
    vec.push_back(x);
  }
  // vec holds a dangling borrow but is only destroyed here.
}
