// Example 68: threads share a mutex-protected string through a shared owner, lock, append, print.
// std2::arc<std2::mutex<string>> maps to std::shared_ptr to a monitor class (the std:: idiom our rules accept).
#include <cstdio>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

class LockedString {
  std::mutex m_;
  std::string s_;

public:
  void append_and_print() {
    std::scoped_lock lock(m_);
    s_.append("!");
    std::puts(s_.c_str());
  }
};

void entry_point(std::shared_ptr<LockedString> data, int thread_id) {
  (void)thread_id;
  data->append_and_print();
}

int main() {
  auto shared = std::make_shared<LockedString>();
  std::vector<std::jthread> threads;
  for (int i = 0; i < 4; ++i)
    threads.emplace_back(entry_point, shared, i);
}
