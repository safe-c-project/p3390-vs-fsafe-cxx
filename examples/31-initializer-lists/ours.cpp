// Circle 31: initializer_list assigned from a braced list, then used after its backing array died.
#include <cstdio>
#include <initializer_list>
#include <string>
#include <string_view>
#include <vector>

static void println(std::string_view sv) { std::printf("%s\n", std::string(sv).c_str()); }

int main() {
  std::initializer_list<std::string_view> initlist;
  std::string s{"Hello"};
  std::string t{"World"};
  initlist = {s, t, s, t};
  std::vector<std::string_view> vec(initlist);
  for (std::string_view sv : vec)
    println(sv);
}
