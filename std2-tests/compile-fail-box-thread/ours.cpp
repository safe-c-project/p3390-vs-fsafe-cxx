// Port of compile-fail/box_thread: every thread gets a copy of one owning pointer to a string
// and appends to it. Circle rejects the copy of box (deleted). std::unique_ptr would also be
// uncopyable, so the copy is made with std::shared_ptr, which makes the shared mutation (a data
// race) reachable.
#include <chrono>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <vector>
void entry_point(std::shared_ptr<std::string> data, int thread_id) {
  data->append("\xF0\x9F\x94\xA5");
  std::cout << *data << "\n";
  std::this_thread::sleep_for(std::chrono::milliseconds(10));
}
int main() {
  std::shared_ptr<std::string> shared_data = std::make_shared<std::string>("Hello world - ");
  std::vector<std::jthread> threads;
  for (int i = 0; i < 10; ++i)
    threads.push_back(std::jthread(entry_point, shared_data, i));
  for (std::jthread& t : threads)
    t.join();
}
