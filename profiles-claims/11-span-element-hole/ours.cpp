// Known hole: an element read through a std::span parameter over views is tied to the vector, not to the string the view points at. Fix in progress.
#include <span>
#include <string>
#include <string_view>
#include <vector>
std::string_view first(std::span<const std::string_view> s) { return s[0]; }
int main() {
  std::vector<std::string_view> vs;
  std::string_view r;
  { std::string t(100, 't'); vs.push_back(t); r = first(vs); }
  return r[50];
}
