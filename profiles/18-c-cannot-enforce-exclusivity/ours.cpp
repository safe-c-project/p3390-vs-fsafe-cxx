// Baxter 18: same binding with "mut x"; Circle accepts. The plain C++ form is identical to 17.
int main() {
  int x = 1;
  int& ref = x;
  (void)ref;
}
