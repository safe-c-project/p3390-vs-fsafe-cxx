// Without lifetime parameters a class may not store a borrow: borrows are second class by default.
#include <string_view>

struct Token {
  std::string_view text;  // ERROR: a field that holds a borrow
  int line = 0;
};

int main() { return 0; }
