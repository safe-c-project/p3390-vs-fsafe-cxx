// Circle 39: f1/(a, b) takes two borrows with independent lifetimes. That is the default for
// reference parameters here, so no annotation is needed.
#include <cstdio>

// A function type.
using F1 = void(int &, int &);

// A function declaration with the same type.
void f1(int &a, int &b) { std::printf("%d %d\n", a, b); }

int main() {
  int x = 1;
  int y = 2;
  F1 *fp = f1;
  fp(x, y);
}
