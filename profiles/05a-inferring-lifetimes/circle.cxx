int main() {
  std::map<int, int> map;

  // r4 is constrained by lifetimes of map and 40.
  int& r4 = f4(map, 40);

  // *Incorrectly* rejects usage of r4. r4 is constrained to the lifetime
  // of the temporary 40, which expired at the end of the above statement.
  int x = r4;

  // r5 is constrained by lifetimes of 50 and 51.
  const int& r5 = f5(50, 51);

  // *Correctly* rejects usage of r5. The reference refers to one of the
  // two expired temporaries. This use would be a use-after-free.
  int y = r5;

  // r6 is constrained by the lifetime of 60.
  const int& r6 = f6(60);

  // *Incorrectly* rejects usage of r6.
  // The return reference r6 should not be constrained by the lifetime of 60.
  int z = r6;
}