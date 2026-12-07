// Circle 46: Vec keeps its elements behind T* and declares `T __phantom_data` so the drop check
// knows the destructor may use T. C++ has no phantom member. A [[gsl::Owner]] container is
// checked more strictly instead: it may not outlive anything its elements borrow, whether or
// not the destructor touches them.
#include <memory>
#include <string>
#include <string_view>

#ifndef __SAFE_CXX__
#define __unsafe
#endif

template <typename T> struct [[gsl::Owner]] Vec {
  Vec() = default;
  Vec(const Vec &) = delete;
  Vec &operator=(const Vec &) = delete;
  __unsafe ~Vec() { std::allocator<T>().deallocate(_data, 1); }

  // Pointer to the data.
  T *_data = nullptr;
};

// A container of borrows: refused, so its destructor can never see a dead object.
int main() {
  Vec<std::string_view> v;
  std::string s = "x";
}
