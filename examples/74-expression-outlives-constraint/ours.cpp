// Circle 74 (proposed): make_box where(T:T(rel args...)) ties the result's lifetimes to the arguments
// that build T. We have no such constraint; the closest is a plain forwarding factory.
#include <cstdio>
#include <memory>
#include <string>
#include <utility>

template <typename T, typename... Ts> std::unique_ptr<T> make_box(Ts... args) {
  return std::make_unique<T>(std::move(args)...);
}

int main() {
  auto b = make_box<std::string>(std::string("hi"));
  std::puts(b->c_str());
}
