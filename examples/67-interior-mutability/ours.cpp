// Circle 67: std2::mutex<T> owns T and a lock; lock() returns a guard whose borrow() hands out T^,
// and the guard unlocks in its destructor. Closest C++: the same shape with a reference in the guard.
#include <cstdio>
#include <mutex>
#include <string>
#include <utility>

template <class T> class mutex {
  T data_;
  std::mutex mtx_;

public:
  class lock_guard {
    friend class mutex;
    mutex &m_;

    explicit lock_guard(mutex &m) noexcept : m_(m) {}

  public:
    ~lock_guard() { m_.mtx_.unlock(); }

    T &borrow() noexcept { return m_.data_; }
  };

  explicit mutex(T data) noexcept : data_(std::move(data)) {}

  mutex(const mutex &) = delete;

  // C++ has no interior mutability, so lock() cannot take *this as const.
  lock_guard lock() {
    mtx_.lock();
    return lock_guard(*this);
  }
};

int main() {
  mutex<std::string> m(std::string("Hello"));
  auto guard = m.lock();
  std::string &s = guard.borrow();
  s.append("!");
  std::puts(s.c_str());
}
