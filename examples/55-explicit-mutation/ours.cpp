// Example 55: pass one local by mutable ref, const ref, and rvalue ref; then write to std::cout.
#include <iostream>
#include <utility>

void f1(int &x) { x += 1; }
void f2(const int &x) { (void)x; }
void f3(int &x) { x += 1; }
void f4(const int &x) { (void)x; }
void f5(int &&x) { (void)x; }

int main() {
  int x = 1;

  f1(x);
  f1(x);

  f2(x);
  f2(x);

  f3(x);
  f3(x);

  f4(x);
  f4(x);

  f5(std::move(x));

  std::cout << "Hello mutation\n";
}
