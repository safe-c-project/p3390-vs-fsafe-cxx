// Circle 23: string_view bound to the temporary from s + "World\n", used after the temporary dies.
#include <cstdio>
#include <string>
#include <string_view>

static void println(std::string_view sv) { std::printf("%s\n", std::string(sv).c_str()); }

int main() {
  std::string s("Hellooooooooooooooo ");
  std::string_view sv = s + "World\n";
  println(sv);
}
