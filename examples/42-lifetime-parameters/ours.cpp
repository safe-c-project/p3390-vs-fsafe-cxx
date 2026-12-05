// Circle 42: function template f/(a, b where a : b)(T^/a x, const T^/b y).
// We have no lifetime parameters; the closest declaration drops the where-clause.
template <typename T> void f(T &x, const T &y) {}

int main() {
  int x = 1;
  int y = 2;
  f(x, y);
}
