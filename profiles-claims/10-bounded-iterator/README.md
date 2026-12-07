# Claim program 10-bounded-iterator

Backs a row of [Claims in Why Safety Profiles Failed](../../README.md#claims-in-why-safety-profiles-failed); paper section 5 C++ is too irregular for Profiles.

libc++ bounded iterators carry their range, so stepping 100 past a 4-element vector stops the program.

## -fsafe-cxx version (traps)

```cpp
// Paper 5: a Rust iterator keeps the pointer and length together. libc++'s bounded iterators do the same at run time.
#include <vector>
int at_offset(std::vector<int> &v, int i) { return *(v.begin() + i); }
int main() {
  std::vector<int> v(4);
  return at_offset(v, 100);
}
```
