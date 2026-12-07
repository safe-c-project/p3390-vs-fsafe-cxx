// [[clang::lifetimebound]] on a says the result borrows only a; it is checked where the body is compiled.
const int &pick(const int &a [[clang::lifetimebound]], const int &b);
int g() {
  int x = 1;
  const int &r = pick(x, 2);
  return r;
}
