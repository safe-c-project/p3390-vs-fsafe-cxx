// Port of compile-fail/unsafe/pointer_offset: offset and subscript a raw pointer out of bounds.
int main() {
  int data[10]{};
  int* p = data;
  int* p2 = p + 12;
  int x = p[30];
  (void)p2;
  (void)x;
}
