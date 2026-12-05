// Circle 03: use of an empty box, then use after the box is moved out.
// std::unique_ptr is the analog of std2::box; its empty state is the C++ version of "uninitialized".
// Element is std::string, not string_view: our rules refuse a borrow inside unique_ptr, which is not
// what this example tests.
#include <cstdio>
#include <memory>
#include <string>

int main() {
  std::unique_ptr<std::string> p;
  std::printf("%s\n", p->c_str());  // Circle error 1: p is uninitialized (here: null deref)
  p = std::make_unique<std::string>(std::string("Hello Safety"));
  std::printf("%s\n", p->c_str());
  auto q = std::move(p);
  std::printf("%s\n", p->c_str());  // Circle error 2: p is uninitialized (here: use after move)
}
