// Port of compile-fail/panic/divide_zero: division by zero must stop the program.
int main() {
  int x = 20;
  int y = 0;
  int z = x / y;
  (void)z;
}
