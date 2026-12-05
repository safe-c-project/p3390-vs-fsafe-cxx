// Circle 30: the two assignments from 29, where each braced list's backing array dies at the end
// of the statement and leaves the initializer_list dangling.
#include <initializer_list>
#include <string>
#include <string_view>

int main() {
  std::initializer_list<std::string_view> initlist1;
  std::initializer_list<std::string_view> initlist2;

  std::string s = "Hello";
  std::string t = "World";

  // initializer lists holds dangling pointers into backing array.
  initlist1 = {s, s, s, s};
  initlist2 = {t, t, t, t};
}
