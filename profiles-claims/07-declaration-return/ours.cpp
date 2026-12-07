// Paper 2.2: a declaration-only function returning a reference. With no annotation the result borrows every argument.
const int &pick(const int &a, const int &b);
int g() {
  int x = 1;
  const int &r = pick(x, 2); // 2 is a temporary
  return r;
}
