// Port of compile-fail/mutex1: a mutable borrow of the guarded int escapes the lock and is
// written after the lock is released. std::mutex guards no data, so the guarded int lives in a
// monitor class whose locked method hands out the reference.
#include <mutex>
class Mutex {
  std::mutex m_;
  int value_{};
public:
  explicit Mutex(int v) : value_(v) {}
  int& lock_and_borrow() {
    std::scoped_lock guard(m_);
    return value_;
  }
};
int main() {
  Mutex mtx(14);
  int& x = mtx.lock_and_borrow();
  x = 7331;
}
