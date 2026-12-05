// Port of compile-fail/thread4: a thread receives a mutable borrow of a local.
#include <functional>
#include <thread>
void foo(int& x) {}
int main() {
  int x = 1337;
  std::jthread t(foo, std::ref(x));
}
