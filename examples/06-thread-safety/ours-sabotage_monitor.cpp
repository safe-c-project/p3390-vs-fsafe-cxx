// Circle 06 "drp lock_guard" sabotage in monitor form: a locked method hands out a reference to the
// guarded string, and the caller reads it after the lock is released (data race).
#include <cstdio>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

class Shared {
  std::mutex m;
  std::string s{"Hello world - "};

public:
  const std::string &append(std::string what) {
    std::scoped_lock lock(m);
    s.append(what);
    return s;
  }
};

void entry_point(std::shared_ptr<Shared> data, int thread_id) {
  const std::string &s = data->append("x");
  std::printf("%s\n", s.c_str());
}

int main() {
  auto shared_data = std::make_shared<Shared>();
  std::vector<std::jthread> threads{};
  for (int i = 0; i < 10; ++i)
    threads.push_back(std::jthread(entry_point, shared_data, i));
}
