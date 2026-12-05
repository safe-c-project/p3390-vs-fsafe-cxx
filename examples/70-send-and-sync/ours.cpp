// Circle 70: std2::arc is send and sync when T is both; it hands out only const borrows.
// Closest C++: std::shared_ptr<const T>, which our fixed thread rule lets a thread receive.
#include <cstdio>
#include <memory>
#include <string>
#include <thread>

void entry_point(std::shared_ptr<const std::string> s) { std::puts(s->c_str()); }

int main() {
  auto s = std::make_shared<const std::string>(std::string("Hello"));
  std::jthread t(entry_point, s);
}
