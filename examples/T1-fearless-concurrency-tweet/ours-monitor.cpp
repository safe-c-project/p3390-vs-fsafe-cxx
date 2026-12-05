#include <memory>
#include <mutex>
#include <print>
#include <string>
#include <thread>
#include <vector>

// A monitor class: the string is private and every method locks first, so no
// thread can reach it without the lock.
class SharedString {
  std::mutex m_{};
  std::string s_{};

public:
  explicit SharedString(std::string s) : s_(std::move(s)) {}
  void append_and_print(std::string tail) {
    std::lock_guard<std::mutex> lock(m_);
    s_ += tail;
    std::println("{}", s_);
  }
};

int main() {
  auto shared_data = std::make_shared<SharedString>(std::string("Hello world - "));
  std::vector<std::jthread> threads;
  for (int i = 0; i < 15; i++)
    threads.emplace_back([shared_data] { shared_data->append_and_print("🔥"); });
}
