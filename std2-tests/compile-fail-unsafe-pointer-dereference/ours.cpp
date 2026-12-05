// Port of compile-fail/unsafe/pointer_dereference: dereference a raw (null) pointer.
int main() {
  int* p = nullptr;
  int x = *p;
  (void)x;
}
