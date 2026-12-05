// Port of compile-fail/panic/divide_overflow: INT_MIN / -1 must stop the program.
#include <climits>
int main() {
  int x = INT_MIN;
  int y = -1;
  int z = x / y;
  (void)z;
}
