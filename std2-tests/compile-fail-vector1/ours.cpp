// Port of compile-fail/vector1: a vector of string_view keeps a view of an array that went out
// of scope, then the vector is used.
#include <array>
#include <string_view>
#include <vector>
int main() {
  std::vector<std::string_view> strs = {};
  {
    const std::array<char, 5> buf = {'h', 'e', 'l', 'l', 'o'};
    std::string_view sv(buf.begin(), buf.end());
    strs.push_back(sv);
  }
  strs.size();
}
