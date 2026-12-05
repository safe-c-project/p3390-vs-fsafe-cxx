// Circle 27: slice_iterator keeps raw pointers into a slice and yields borrows tied to it.
// Closest C++: a view class with the same two pointer fields; next() returns nullptr at the end.
#include <cstdio>
#include <span>
#include <vector>

#ifndef __SAFE_CXX__
#define __unsafe
#endif

template <class T> class [[gsl::Pointer]] slice_iterator {
  T *p_ = nullptr;
  T *end_ = nullptr;

public:
  __unsafe explicit slice_iterator(std::span<T> s [[clang::lifetimebound]]) noexcept
      : p_(s.data()), end_(s.data() + s.size()) {}

  __unsafe T *next() noexcept [[clang::lifetimebound]] {
    if (p_ == end_) return nullptr;
    return p_++;
  }
};

int main() {
  std::vector<int> vec{1, 2, 3};
  slice_iterator<int> it{std::span<int>(vec)};
  while (int *x = it.next()) std::printf("%d\n", *x);
}
