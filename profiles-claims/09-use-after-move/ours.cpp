// Paper 5: Rust passes by value with relocation. Here std::move leaves a moved-from object that may not be used.
#include <string>
#include <utility>
void take(std::string s);
std::size_t f() {
  std::string s = "hello";
  take(std::move(s));
  return s.size();
}
