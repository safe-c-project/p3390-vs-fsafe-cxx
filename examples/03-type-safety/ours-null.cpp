// Circle 03, first error only: dereference of an empty unique_ptr (Circle: compile-time error).
#include <cstdio>
#include <memory>
#include <string>

int main() {
  std::unique_ptr<std::string> p;
  std::printf("%s\n", p->c_str());
}
