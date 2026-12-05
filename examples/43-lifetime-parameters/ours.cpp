// Example 43: mutable borrow of x and shared borrow of y passed to one call (distinct objects).
template <typename T> void f(T &x, const T &y) { x = y; }

int main() {
  int x = 1;
  int y = 2;
  f(x, y);
  return x == 2 ? 0 : 1;
}
