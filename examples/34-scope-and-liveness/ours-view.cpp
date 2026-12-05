// Circle 34 with string_view as the rebindable borrow (no &x, which our rules ban outright).
#include <string>
#include <string_view>

void f(std::string_view) {}

int main() {
  std::string_view ref;
  {
    std::string x = "1";
    ref = x;
    f(ref);
    std::string y = "2";
    ref = y;
    f(ref);
  }
  f(ref);
}
