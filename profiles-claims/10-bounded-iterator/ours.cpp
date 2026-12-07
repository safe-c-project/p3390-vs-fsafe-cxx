// Paper 5: a Rust iterator keeps the pointer and length together. libc++'s bounded iterators do the same at run time.
#include <vector>
int at_offset(std::vector<int> &v, int i) { return *(v.begin() + i); }
int main() {
  std::vector<int> v(4);
  return at_offset(v, 100);
}
