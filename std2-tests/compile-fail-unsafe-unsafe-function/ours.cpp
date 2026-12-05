// Port of compile-fail/unsafe/unsafe_function: call a function declared without `safe`.
int f();
int main() {
  f();
}
