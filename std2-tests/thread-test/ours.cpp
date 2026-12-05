// Port of thread_test: arc<mutex<int>> -> std::shared_ptr to a monitor class (std::mutex guards
// no data, so the int lives beside the mutex). std2::thread detaches on drop; std::jthread joins,
// so the "detach on drop" block calls detach() explicitly. shared_mutex<box<int>> -> a monitor
// with std::shared_mutex and a std::unique_ptr<int>. Send/sync static_asserts have no analog.
#include <chrono>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <stdexcept>
#include <thread>
#include <vector>
template <class T, class U>
void assert_eq(const T& t, const U& u) { if (!(t == u)) throw std::runtime_error("unequal values"); }

class IntMutex {
  std::mutex m_;
  int value_{};
public:
  explicit IntMutex(int v) : value_(v) {}
  void set(int v) {
    std::scoped_lock guard(m_);
    value_ = v;
  }
  void add(int v) {
    std::scoped_lock guard(m_);
    value_ += v;
  }
  int get() {
    std::scoped_lock guard(m_);
    return value_;
  }
};

int add(std::shared_ptr<IntMutex> mtx, int x, int y) {
  auto z = x + y;
  mtx->set(z);
  return z;
}

struct send_callable {
  int x_ = 42;
  int operator()(int x) {
    x_ = 24;
    return x_ + x;
  }
};

void thread_constructor() {
  std::shared_ptr<IntMutex> mtx = std::make_shared<IntMutex>(1337);
  {
    std::jthread t(add, mtx, 1, 2);
    int r = mtx->get();
    if (r != 1337) assert_eq(r, 1 + 2);
    t.join();
  }
  {
    std::jthread t(add, mtx, 1, 2);
    std::this_thread::sleep_for(std::chrono::milliseconds(250));
    t.detach();
  }
  {
    std::jthread t(add, mtx, 2, 1);
    t.detach();
  }
  {
    std::jthread t(send_callable{}, 24);
    t.join();
  }
  std::this_thread::sleep_for(std::chrono::seconds(1));
}

void adder(std::shared_ptr<IntMutex> m) {
  std::this_thread::sleep_for(std::chrono::milliseconds(250));
  for (int i = 0; i < 10'000; ++i)
    m->add(1);
}

void mutex_test() {
  std::vector<std::jthread> threads = {};
  std::shared_ptr<IntMutex> sp = std::make_shared<IntMutex>(0);
  int const num_threads = 8;
  for (int i = 0; i < num_threads; ++i)
    threads.push_back(std::jthread(adder, sp));
  for (std::jthread& t : threads)
    t.join();
  int const val = sp->get();
  auto const expected = num_threads * 10'000;
  assert_eq(val, expected);
}

class BoxSharedMutex {
  std::shared_mutex m_;
  std::unique_ptr<int> value_;
public:
  explicit BoxSharedMutex(int v) : value_(std::make_unique<int>(v)) {}
  void increment() {
    std::unique_lock guard(m_);
    *value_ += 1;
  }
  int read() {
    std::shared_lock guard(m_);
    return *value_;
  }
};

constexpr int num_iters = 10'000;
constexpr int num_writer_threads = 4;
constexpr int num_reader_threads = 8;
constexpr int value = num_writer_threads * num_iters;

void shared_mutex_test() {
  std::vector<std::jthread> threads = {};
  std::shared_ptr<BoxSharedMutex> sp = std::make_shared<BoxSharedMutex>(0);
  auto writer = [](std::shared_ptr<BoxSharedMutex> sp) {
    std::this_thread::sleep_for(std::chrono::milliseconds(250));
    for (int i = 0; i < num_iters; ++i) {
      std::this_thread::yield();
      sp->increment();
    }
  };
  auto reader = [](std::shared_ptr<BoxSharedMutex> sp) {
    std::this_thread::sleep_for(std::chrono::milliseconds(250));
    int v = 0;
    do {
      std::this_thread::yield();
      v = sp->read();
    } while (v < value);
  };
  for (int i = 0; i < num_writer_threads; ++i)
    threads.push_back(std::jthread(writer, sp));
  for (int i = 0; i < num_reader_threads; ++i)
    threads.push_back(std::jthread(reader, sp));
  for (std::jthread& t : threads)
    t.join();
  assert_eq(sp->read(), value);
}

int main() {
  thread_constructor();
  mutex_test();
  shared_mutex_test();
}
