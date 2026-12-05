// Circle 06: ten threads share a string through arc<mutex<string>>, each appends under the lock.
// C++ has no mutex<T>; the plain analog is shared_ptr to a struct holding a mutex and the string.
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

struct Shared {
  std::mutex m;
  std::string s;
};

void entry_point(std::shared_ptr<Shared> data, int thread_id) {
  std::lock_guard<std::mutex> lock_guard(data->m);
  std::string &s = data->s;
  s.append("x");
  std::printf("%s\n", s.c_str());
  sleep_1s();
}

int main() {
  auto shared_data = std::make_shared<Shared>();
  shared_data->s = "Hello world - ";
  std::vector<std::jthread> threads{};
  for (int i = 0; i < 10; ++i)
    threads.push_back(std::jthread(entry_point, shared_data, i));
}
