// Circle 02: vector of string_views; one view points into a string that goes out of scope.
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

static void println(std::string_view sv) { std::printf("%s\n", std::string(sv).c_str()); }

int main() {
  std::vector<std::string_view> views{};
  views.push_back("From a string literal");
  std::string s1("From string object 1");
  views.push_back(s1);
  {
    std::string s2("From string object 2");
    views.push_back(s2);
  }
  println("Printing from the outer scope:");
  for (std::string_view sv : views)
    println(sv);
}
