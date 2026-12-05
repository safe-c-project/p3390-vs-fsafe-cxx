// Circle 71: std2::cell gives get/set through a const borrow (interior mutability), declared sync(false).
// Closest C++: a mutable member behind const get/set.
#include <cstdio>
#include <utility>

template <class T> class cell {
  mutable T t_{};

public:
  T get() const { return t_; }
  void set(T t) const { t_ = std::move(t); }
};

int main() {
  const cell<int> c;
  c.set(5);
  std::printf("%d\n", c.get());
}
