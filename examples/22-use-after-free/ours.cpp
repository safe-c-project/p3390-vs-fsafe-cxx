// Circle 22 (legacy C++, compiled without safety): string_view bound to a temporary string.
#include <iostream>
#include <string>
#include <string_view>

int main() {
  std::string s = "Hellooooooooooooooo ";
  std::string_view sv = s + "World\n";
  std::cout << sv;
}
