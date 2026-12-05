// Circle 36: view into s, then s is assigned, then the view is used.
#include <cstdio>
#include <string>
#include <string_view>

static void println(std::string_view sv) { std::printf("%s\n", std::string(sv).c_str()); }

int main() {
  std::string s("Hello safety");
  std::string_view view = s;
  s = std::string("A different string");
  println(view);
}
