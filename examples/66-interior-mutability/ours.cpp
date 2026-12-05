// Circle 66: unsafe_cell::get strips const from its payload; interior-mutable types build on it.
// Closest C++: the same class with const_cast; a user's get() needs both & and const_cast.
#include <utility>

template <class T> class unsafe_cell {
  T t_{};

public:
  unsafe_cell() = default;
  explicit unsafe_cell(T t) noexcept : t_(std::move(t)) {}

  T *get() const noexcept { return const_cast<T *>(&t_); }
};

int main() {
  const unsafe_cell<int> c(1);
  *c.get() = 2;
}
