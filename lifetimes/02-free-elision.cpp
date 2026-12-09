// A free function's result borrows from its parameters of the same type, else from all of them.
#include <string>
#include <string_view>

const std::string& longer(const std::string& a, const std::string& b) {
  return a.size() >= b.size() ? a : b;  // borrows a or b: both are sources
}

std::string_view first_word(const std::string& s) {
  return std::string_view(s).substr(0, s.find(' '));
}

int main() {
  std::string a = "hello";
  std::size_t n = 0;
  {
    std::string b = "hi";
    const std::string& r = longer(a, b);
    n += r.size();  // fine: a and b are both alive
  }
  std::string_view w = first_word(std::string("hello world"));  // ERROR: temporary string
  return n + w.size();
}
