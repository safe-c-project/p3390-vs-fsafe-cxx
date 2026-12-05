// Circle 09: a safe operator[] checks the index and panics before the unchecked access.
// Our escape is per function: the __unsafe operator[] does the check, then the raw access.
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <vector>

#ifndef __SAFE_CXX__
#define __unsafe
#endif

template <typename T> class vec {
  std::vector<T> v_{};

public:
  void push_back(T t) { v_.push_back(std::move(t)); }
  std::size_t size() const { return v_.size(); }
  __unsafe const T &operator[](std::size_t i) const [[clang::lifetimebound]] {
    if (i >= size()) {
      std::puts("vector subscript is out-of-bounds");
      std::abort();
    }
    return v_.data()[i];
  }
};

int main() {
  vec<int> v;
  v.push_back(1);
  v.push_back(2);
  std::printf("%d\n", v[1]);
}
