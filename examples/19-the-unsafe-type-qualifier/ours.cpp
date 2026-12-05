// Circle 19: emplace_back direct-initializes T with an unsafe ctor; allowed because T is unsafe String.
// We have no unsafe type qualifier; the __unsafe constructor is called without any marker.
#ifndef __SAFE_CXX__
#define __unsafe
#endif

template <typename T> struct Vec {
  Vec();
  void push_back(T obj);

  template <typename... Ts> void emplace_back(Ts... obj) {
    // Direct initialization with the String(const char*) ctor; Circle relocates obj, a pointer copy is the same.
    push_back(T(obj...));
  }
};

struct String {
  __unsafe String(const char *); // Unchecked ctor.
};

int main() {
  Vec<String> vec{};
  vec.emplace_back("A string");
}
