// Circle 41: an outlives-constraint between two parameter lifetimes, /(a, b where a : b).
// We have no lifetime parameters; the closest type drops the constraint.
using F2 = void(int &x, int &y);

F2 f;
void f(int &x, int &y) { x += y; }

int main() {
  int x = 1;
  int y = 2;
  f(x, y);
}
