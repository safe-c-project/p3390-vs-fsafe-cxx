// Was a hole, now fixed: an element read through a std::span parameter over views borrows what the element views, so r cannot outlive t.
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
