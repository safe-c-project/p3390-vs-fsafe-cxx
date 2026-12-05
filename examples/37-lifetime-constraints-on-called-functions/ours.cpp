// Circle 37: get_x returns a borrow of x, get_y of y; y dies, so only the ref2 use is a bug.
// int^ has no rebindable C++ equivalent without &x, so the borrows are string_views of strings.
#include <cstdio>
#include <string>
#include <string_view>


std::string_view get_x(std::string_view x [[clang::lifetimebound]], std::string_view y) { return x; }
std::string_view get_y(std::string_view x, std::string_view y [[clang::lifetimebound]]) { return y; }

int main() {
  std::string_view ref1;
  std::string_view ref2;
  std::string x = "1";
  {
    std::string y = "2";
    ref1 = get_x(x, y);
    ref2 = get_y(x, y);
  }
  char val1 = ref1[0];  // OK.
  char val2 = ref2[0];  // Circle: borrow checker error.
  std::printf("%c %c\n", val1, val2);
}
