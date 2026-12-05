// Port of compile-fail/string_view1: a string_view outlives the array it views.
#include <array>
#include <string_view>
int main() {
  std::string_view sv;
  {
    std::array<char, 4> buf = {};
    sv = std::string_view(buf);
  }
  (void)sv.size();
}
