// Paper 4: the result depends on y, and the caller uses it after y is gone. No annotation: f's contract is inferred from its body.
const int &f(const int &x, const int &y) { return y; }
int g() {
  int x = 1;
  const int &r = f(x, 2); // the temporary 2 dies at the end of this statement
  return r;
}
