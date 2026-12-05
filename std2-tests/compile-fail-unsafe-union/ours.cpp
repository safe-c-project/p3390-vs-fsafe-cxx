// Port of compile-fail/unsafe/union: read an inactive union member.
union Variant {
  float f;
  double d;
  int i;
  long l;
};
int main() {
  Variant v;
  v.d = 3.14;
  float f = v.f;
  (void)f;
}
