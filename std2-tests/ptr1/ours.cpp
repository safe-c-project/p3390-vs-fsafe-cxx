// Port of ptr1, the parts without lifetime parameters: call a function template by value and
// take a pointer to one of its instantiations. func1 (int^/static, where-clauses) has no C++ form.
template <typename T>
void call(T) {}
void func2(int x) {
  call(x);
}
int main() {
  void (*pf)(int) = call<int>;
  (void)pf;
  func2(1);
}
