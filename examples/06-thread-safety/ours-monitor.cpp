// Circle 06 rewritten the way our rules ask: a monitor class (mutex field, private data, locked methods).
#include <chrono>
#include <cstdio>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

// __unsafe is predefined under -fsafe-cxx; to other compilers it is nothing.
#ifndef __SAFE_CXX__
#define __unsafe
#endif

// Circle wraps this call in an unsafe block.
__unsafe void sleep_1s() { std::this_thread::sleep_for(std::chrono::seconds(1)); }

class Shared {
  std::mutex m;
  std::string s{"Hello world - "};

public:
  void append_and_print(std::string what) {
    std::scoped_lock lock(m);
    s.append(what);
    std::printf("%s\n", s.c_str());
  }
};

void entry_point(std::shared_ptr<Shared> data, int thread_id) {
  data->append_and_print("x");
  sleep_1s();
}

int main() {
  auto shared_data = std::make_shared<Shared>();
  std::vector<std::jthread> threads{};
  for (int i = 0; i < 10; ++i)
    threads.push_back(std::jthread(entry_point, shared_data, i));
}
