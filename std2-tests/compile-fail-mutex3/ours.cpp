// Port of compile-fail/mutex3: move (relocate) a mutex.
#include <mutex>
int main() {
  std::mutex mtx;
  std::mutex mtx2 = std::move(mtx);
}
