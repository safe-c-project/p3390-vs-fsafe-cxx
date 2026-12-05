// Port of compile-fail/unsafe/pointer_unsafe, function f3 only (the one that makes Circle reject
// the file). f1 uses an unsafe block and f2 the `unsafe` pointer qualifier; neither has a plain
// C++ form.
void f3() {
  int x = 0;
  int* p = &x;
  int y = *p;
  ++p;
  p++;
  p = p + 1;
  bool pred = p < p;
  (void)y;
  (void)pred;
}
int main() { f3(); }
