// Circle 28: std2::vector::push_back grows the buffer, then writes t into raw storage with __rel_write.
// C++: a [[gsl::Owner]] container owns a raw buffer and placement-constructs into it. Only its
// __unsafe methods may touch the raw storage; code that uses it is checked.
#include <cstddef>
#include <memory>
#include <utility>

#ifndef __SAFE_CXX__
#define __unsafe
#endif

template <class T> class [[gsl::Owner]] vector {
  T *p_ = nullptr;
  std::size_t size_ = 0;
  std::size_t capacity_ = 0;

  __unsafe void grow() {
    std::size_t cap = capacity_ ? 2 * capacity_ : 4;
    T *p = std::allocator<T>().allocate(cap);
    for (std::size_t i = 0; i < size_; ++i) {
      std::construct_at(p + i, std::move(p_[i]));
      std::destroy_at(p_ + i);
    }
    if (p_) std::allocator<T>().deallocate(p_, capacity_);
    p_ = p;
    capacity_ = cap;
  }

public:
  vector() = default;
  vector(const vector &) = delete;
  vector &operator=(const vector &) = delete;
  __unsafe ~vector() {
    std::destroy_n(p_, size_);
    if (p_) std::allocator<T>().deallocate(p_, capacity_);
  }

  __unsafe void push_back(T t) {
    if (capacity_ == size_) grow();
    std::construct_at(p_ + size_, std::move(t));
    ++size_;
  }
};

int main() {
  vector<int> v;
  v.push_back(1);
}
