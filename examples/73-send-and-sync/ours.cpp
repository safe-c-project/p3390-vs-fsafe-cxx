// Circle 73: std2::thread's constructor requires F and Args to be send and to outlive /static.
// A library cannot state that in C++; the checker applies a fixed rule to std::jthread instead.
#include <cstdio>
#include <string>
#include <thread>
#include <utility>

int main() {
  std::string s = "Hello";
  std::jthread t([](std::string s) { std::puts(s.c_str()); }, std::move(s));
}
