// Circle 34: a rebindable borrow is pointed at x, then at y; y dies while the borrow is still used.
void f(int) {}

int main() {
  int *ref;
  {
    int x = 1;
    ref = &x;
    f(*ref);
    int y = 2;
    ref = &y;
    f(*ref);
  }
  f(*ref);
}
