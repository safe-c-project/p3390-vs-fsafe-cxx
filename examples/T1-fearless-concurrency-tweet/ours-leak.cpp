#include <mutex>
#include <string>
#include <string_view>

template <class T> class MutexProtected {
  std::mutex m_{};
  T value_{};

public:
  template <class F> void with_lock(F f) {
    std::lock_guard<std::mutex> lock(m_);
    f(value_);
  }
};

int main() {
  MutexProtected<std::string> data;
  std::string_view leaked;
  // The borrow escapes the callback, so it outlives the lock.
  data.with_lock([&](std::string &s) { leaked = s; });
  return (int)leaked.size();
}
