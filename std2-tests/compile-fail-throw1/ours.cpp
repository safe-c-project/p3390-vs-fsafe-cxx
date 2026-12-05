// Port of compile-fail/throw1: throw a string_view of a local string; the handler reads it
// after the string was destroyed by unwinding.
#include <iostream>
#include <string>
#include <string_view>
int main() {
  try {
    std::string s("A stack string");
    std::string_view sv = s;
    throw sv;
  } catch (std::string_view sv) {
    std::cout << sv << "\n";
  }
}
