// Circle 13: spawn requires safe(f(args...)); the call that picks the unsafe overload is refused.
// We have no safe-operator, so the constraint cannot be written and both calls compile.
#ifndef __SAFE_CXX__
#define __unsafe
#endif

template <typename F, typename... Args> void spawn(F f, Args... args) { f(args...); }

struct Foo {
  // The int overload is checked.
  void operator()(int) const {}

  // The double overload is unchecked.
  __unsafe void operator()(double) const {}
};

int main() {
  Foo obj{};
  spawn(obj, 1);   // OK
  spawn(obj, 1.1); // Circle: ill-formed, fails requires-clause.
}
