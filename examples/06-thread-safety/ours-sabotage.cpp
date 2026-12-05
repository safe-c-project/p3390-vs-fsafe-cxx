// Circle 06 with "drp lock_guard" uncommented: the lock is released, then the string is read (data race).
#include <cstdio>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

struct Shared {
  std::mutex m;
  std::string s;
};

void entry_point(std::shared_ptr<Shared> data, int thread_id) {
  std::string *s;
  {
    std::lock_guard<std::mutex> lock_guard(data->m);
    s = &data->s;
    s->append("x");
  }
  std::printf("%s\n", s->c_str());  // read outside the lock
}

int main() {
  auto shared_data = std::make_shared<Shared>();
  shared_data->s = "Hello world - ";
  std::vector<std::jthread> threads{};
  for (int i = 0; i < 10; ++i)
    threads.push_back(std::jthread(entry_point, shared_data, i));
}
