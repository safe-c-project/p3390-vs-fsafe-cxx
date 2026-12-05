// Example 59: initialize, mutate, move out of, then copy a string; print the copy.
#include <cstdio>
#include <string>
#include <utility>

int main() {
  std::string s;
  s = std::string("Hello ");
  s.append("World");
  std::string s2 = std::move(s); // s is moved-from and not used again
  std::string s3 = s2;
  std::puts(s3.c_str());
}
