// Baxter 17: Circle refuses an implicit mutable binding to an lvalue; in C++ this is int& ref = x.
int main() {
  int x = 1;
  int& ref = x;
  (void)ref;
}
