// Circle 72: std2::mutex<T> is send and sync when T is send.
// Closest C++: a generic monitor class (mutex field, private data, lock at the start of each method).
#include <cstdio>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>

template <class T> class locked {
  std::mutex m_;
  T data_{};

public:
  void set(T v) {
    std::scoped_lock lock(m_);
    data_ = std::move(v);
  }
  T get() {
    std::scoped_lock lock(m_);
    return data_;
  }
};

void entry_point(std::shared_ptr<locked<std::string>> data) { data->set("Hello"); }

int main() {
  auto data = std::make_shared<locked<std::string>>();
  {
    std::jthread t(entry_point, data);
  }
  std::puts(data->get().c_str());
}
