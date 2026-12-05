// Circle 21: vector has a checked operator[] and an unchecked overload tagged no_runtime_check.
// C++23 allows a multi-argument operator[]; the unchecked overload is an __unsafe function.
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <utility>
#include <vector>

#ifndef __SAFE_CXX__
#define __unsafe
#endif

struct no_runtime_check {};

template <class T> class vector {
  std::vector<T> v_{};

public:
  void push_back(T t) { v_.push_back(std::move(t)); }
  std::size_t size() const { return v_.size(); }

  __unsafe T &operator[](std::size_t i) [[clang::lifetimebound]] {
    if (i >= size()) {
      std::puts("vector subscript is out-of-bounds");
      std::abort();
    }
    return v_.data()[i];
  }
  __unsafe T &operator[](std::size_t i, no_runtime_check) [[clang::lifetimebound]] { return v_.data()[i]; }

  __unsafe const T &operator[](std::size_t i) const [[clang::lifetimebound]] {
    if (i >= size()) {
      std::puts("vector subscript is out-of-bounds");
      std::abort();
    }
    return v_.data()[i];
  }
  __unsafe const T &operator[](std::size_t i, no_runtime_check) const [[clang::lifetimebound]] {
    return v_.data()[i];
  }
};

int main() {
  vector<int> v;
  v.push_back(1);
  v.push_back(2);
  v[0] += v[1, no_runtime_check{}];
  std::printf("%d\n", v[0]);
}
