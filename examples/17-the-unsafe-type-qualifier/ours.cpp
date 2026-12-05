// Circle 17: Vec<unsafe String> lets safe main call String's unsafe constructor through push_back.
// We have no unsafe type qualifier; an __unsafe constructor is called without any marker.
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

  // Copy initialization of the String function parameter.
  vec.push_back("A string");
}
