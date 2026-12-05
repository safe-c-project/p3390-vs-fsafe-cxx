// Circle 18: direct initialization String("A string") calls an unsafe ctor in a safe context: refused.
// We have no unsafe type qualifier and no call-site marker, so this compiles.
#ifndef __SAFE_CXX__
#define __unsafe
#endif

template <typename T> struct Vec {
  Vec();
  void push_back(T obj);
};

struct String {
  __unsafe String(const char *); // Unchecked ctor.
};

int main() {
  Vec<String> vec{};

  // Circle: ill-formed, cannot call unsafe constructor in safe context.
  vec.push_back(String("A string"));
}
