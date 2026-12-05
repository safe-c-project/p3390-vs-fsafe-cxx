// Circle 15: unsafe on a mem-initializer, an if-condition and a match-body.
// We have no call-site marker: an __unsafe function is called like any other.
#ifndef __SAFE_CXX__
#define __unsafe
#endif

// Unchecked function.
__unsafe bool func() { return true; }

struct Foo {
  Foo() : b(func()) {}
  bool b = false;
};

int main() {
  if (func()) {
  }
  int x = func(); // Circle's match with one wildcard arm is just this value
  Foo foo;
  return x && foo.b ? 0 : 1;
}
