// Circle 33: liveness illustration; ordinary code with no borrows.
void f(int) {}

int main() {
  int x = 1;
  f(x);
  x = 2;
  x = 3;
  f(x);
  f(x);
}
