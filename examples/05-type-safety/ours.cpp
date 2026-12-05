// Circle 05: choice type + exhaustive match. Analog: std::variant + std::visit.
#include <cstdio>
#include <string>
#include <variant>

using Value = std::variant<int, float, double, std::string>;

struct Printer {
  void operator()(int v) const { std::printf("%d\n", v); }
  void operator()(float v) const { std::printf("%f\n", v); }
  void operator()(double v) const { std::printf("%f\n", v); }
  void operator()(const std::string &v) const { std::printf("%s\n", v.c_str()); }
};

void print(Value val) { std::visit(Printer{}, val); }

int main() {
  print(Value(5));
  print(Value(101.3f));
  print(Value(3.15159));
  print(Value(std::string("Hello safety")));
}
