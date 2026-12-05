#include <memory>
#include <mutex>
#include <print>
#include <string>
#include <thread>
#include <vector>

// Generic: the value is reachable only inside with_lock's callback, while the
// lock is held (Formlabs' MutexProtected<T>, Rust's Mutex<T> with a closure).
template <class T> class MutexProtected {
  std::mutex m_{};
  T value_{};

public:
  explicit MutexProtected(T v) : value_(std::move(v)) {}
  template <class F> void with_lock(F f) {
    std::lock_guard<std::mutex> lock(m_);
    f(value_);
  }
};

int main() {
  auto data = std::make_shared<MutexProtected<std::string>>(std::string("Hello world - "));
  std::vector<std::jthread> threads;
  for (int i = 0; i < 15; i++)
    threads.emplace_back([data] {
      data->with_lock([](std::string &s) {
        s += "🔥";
        std::println("{}", s);
      });
    });
}
