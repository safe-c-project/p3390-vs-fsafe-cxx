#feature on safety

int main() safe {
  int x = 1;
  int^ ref = mut x;  // Ok. Can bind mutable references in mutable context.
}