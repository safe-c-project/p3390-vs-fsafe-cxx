# thread_test. run

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | rejects |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** we reject safe code.

We reject safe code: std::shared_mutex and std::shared_lock not on the library list (library gaps); detach() refused (std2::thread detaches on drop, safe there because entries are 'static + send). Monitor classes and shared_ptr<IntMutex> themselves pass.

**Accepted rewrite:** [ours-rewrite.cpp](ours-rewrite.cpp). no detach() (the jthread joins at scope end) and the reader/writer monitor uses std::mutex instead of std::shared_mutex, neither of which is accepted by -fsafe-cxx. Safe Rust, on the original shape: accepts.

## Original

```cpp
// Copyright 2024 Christian Mazakas
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

#feature on safety

#include <std2.h>

#include <cstdio>

#include "helpers.h"

int add(std2::arc<std2::mutex<int>> mtx, int x, int y) safe
{
  auto z = x + y;
  int^ r;
  {
    auto guard = mtx->lock();
    r = mut guard.borrow();
    *r = z;
  }
  drp mtx;
  return z;
}

struct send_callable
{
  int x_;

  send_callable() safe
    : x_{42}
  {}

  int operator()(self, int x) noexcept safe {
    self.x_ = 24;
    return self.x_ + x;
  }
};

static_assert(send_callable~is_send);

struct [[unsafe::send(false)]] nonsend_callable
{
  int x_;

  nonsend_callable() safe
    : x_{42}
  {}

  int operator()(self, int x) noexcept safe {
    self.x_ = 24;
    return self.x_ + x;
  }
};

void thread_constructor() safe
{
  std2::arc<std2::mutex<int>> mtx{std2::mutex(1337)};

  static_assert(decltype(add)~is_send);
  static_assert(std2::mutex<int>~is_send);
  static_assert(std2::mutex<int>~is_sync);
  static_assert(std2::arc<std2::mutex<int>>~is_send);
  static_assert(std2::arc<std2::mutex<int>>~is_sync);

  {
    std2::thread t(add, cpy mtx, 1, 2);

    int r = *mtx->lock();
    if (r != 1337) assert_eq(r, 1 + 2);

    t rel.join();
  }

  // test detachment on drop
  {
    std2::thread t(add, cpy mtx, 1, 2);
    unsafe { std::this_thread::sleep_for(std::chrono::milliseconds(250)); }
  }

  {
    std2::thread t(add, cpy mtx, 2, 1);
  }

  {
    std2::thread t(send_callable{}, 24);
    t rel.join();
  }

  // throw a sleep in here so that detached threads run to completion (hopefully)
  // and then valgrind won't complain about any mem leaks
  unsafe { std::this_thread::sleep_for(std::chrono::seconds(1)); }
}

static_assert(std2::mutex<send_callable>~is_send);
static_assert(std2::mutex<send_callable>~is_sync);
static_assert(!std2::mutex<nonsend_callable>~is_send);
static_assert(!std2::mutex<nonsend_callable>~is_sync);

void adder(std2::arc<std2::mutex<int>> m) safe
{
  unsafe { std::this_thread::sleep_for(std::chrono::milliseconds(250)); }
  for (int i = 0; i < 10'000; ++i) {
    auto guard = m->lock();
    int^ x = mut guard.borrow();
    *x += 1;
  }
  drp m;
};

void mutex_test() safe
{
  std2::vector<std2::thread> threads = {};
  std2::arc<std2::mutex<int>> sp{std2::mutex(0)};

  int const num_threads = 8;
  for (int i = 0; i < num_threads; ++i) {
    threads^.push_back(std2::thread(adder, cpy sp));
  }

  for(std2::thread t : rel threads) {
    t rel.join();
  }

  int const val = *sp->lock()^.borrow();
  auto const expected = num_threads * 10'000;
  assert_eq(val, expected);
}

void shared_mutex_test() safe
{
  using value_type = std2::box<int>;
  using mutex_type = std2::shared_mutex<value_type>;

  static_assert(mutex_type~is_send);
  static_assert(mutex_type~is_sync);

  static int const num_iters = 10'000;
  static int const num_writer_threads = 4;
  static int const num_reader_threads = 8;
  static int const value = num_writer_threads * num_iters;

  std2::vector<std2::thread> threads = {};
  std2::arc<mutex_type> sp{mutex_type(std2::box(0))};

  using fn_type = void(*)(std2::arc<mutex_type>) safe;

  auto writer = [](std2::arc<mutex_type> sp) safe {
    unsafe { std::this_thread::sleep_for(std::chrono::milliseconds(250)); }

    for (int i = 0; i < num_iters; ++i) {
      unsafe { std::this_thread::yield(); }

      auto guard = sp->lock();
      value_type^ v = mut guard.borrow();
      mut *v.borrow() += 1;
    }

    drp sp;
  };

  auto reader = [](std2::arc<mutex_type> sp) safe {
    unsafe { std::this_thread::sleep_for(std::chrono::milliseconds(250)); }

    int v = 0;
    do {
      unsafe { std::this_thread::yield(); }

      auto guard = sp->lock_shared();
      value_type const^ v2 = *guard;
      v = **v2;
    } while(v < value);

    drp sp;
  };

  unsafe { fn_type fp1 = +writer; }
  unsafe { fn_type fp2 = +reader; }

  for (int i = 0; i < num_writer_threads; ++i) {
    mut threads.push_back(std2::thread(fp1, cpy sp));
  }

  for (int i = 0; i < num_reader_threads; ++i) {
    mut threads.push_back(std2::thread(fp2, cpy sp));
  }

  for (std2::thread t : rel threads) {
    t rel.join();
  }

  assert_eq(**sp->lock_shared(), value);
}

int main() safe
{
  thread_constructor();
  mutex_test();
  shared_mutex_test();
}
```

## Variant ours-rewrite.cpp (accepts)

```cpp
// Port of thread_test, rewritten. arc<mutex<int>> -> std::shared_ptr to a monitor class (std::mutex
// guards no data, so the int lives beside the mutex). Rewrite changes: no detach(), the jthread
// joins when it goes out of scope; the reader/writer monitor uses std::mutex instead of
// std::shared_mutex. Send/sync static_asserts have no analog.
#include <chrono>
#include <memory>
#include <mutex>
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
  }
  {
    std::jthread t(add, mtx, 2, 1);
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
  std::mutex m_;
  std::unique_ptr<int> value_;
public:
  explicit BoxSharedMutex(int v) : value_(std::make_unique<int>(v)) {}
  void increment() {
    std::scoped_lock guard(m_);
    *value_ += 1;
  }
  int read() {
    std::scoped_lock guard(m_);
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
```

## -fsafe-cxx version (rejects)

```cpp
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
```

Compiler output:

```text
In file included from ours.cpp:10:
In file included from /Library/Developer/CommandLineTools/SDKs/MacOSX.sdk/usr/include/c++/v1/thread:100:
/Library/Developer/CommandLineTools/SDKs/MacOSX.sdk/usr/include/c++/v1/__thread/jthread.h:98:30: error: detaching a thread is not allowed in Safe C++; a detached thread outlives what it uses; let the jthread join
   98 |   _LIBCPP_HIDE_FROM_ABI void detach() { __thread_.detach(); }
      |                              ^
/Library/Developer/CommandLineTools/SDKs/MacOSX.sdk/usr/include/c++/v1/__thread/jthread.h:98:30: error: detaching a thread is not allowed in Safe C++; a detached thread outlives what it uses; let the jthread join
ours.cpp:92:21: error: std::shared_mutex is not allowed in Safe C++; it is not on the Safe C++ library list yet
   92 |   std::shared_mutex m_;
      |                     ^
ours.cpp:97:22: error: std::shared_mutex is not allowed in Safe C++; it is not on the Safe C++ library list yet
   97 |     std::unique_lock guard(m_);
      |                      ^
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,199 +1,141 @@
-// Copyright 2024 Christian Mazakas
-// Distributed under the Boost Software License, Version 1.0. (See accompanying
-// file LICENSE.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
+// Port of thread_test: arc<mutex<int>> -> std::shared_ptr to a monitor class (std::mutex guards
+// no data, so the int lives beside the mutex). std2::thread detaches on drop; std::jthread joins,
+// so the "detach on drop" block calls detach() explicitly. shared_mutex<box<int>> -> a monitor
+// with std::shared_mutex and a std::unique_ptr<int>. Send/sync static_asserts have no analog.
+#include <chrono>
+#include <memory>
+#include <mutex>
+#include <shared_mutex>
+#include <stdexcept>
+#include <thread>
+#include <vector>
+template <class T, class U>
+void assert_eq(const T& t, const U& u) { if (!(t == u)) throw std::runtime_error("unequal values"); }
 
-#feature on safety
+class IntMutex {
+  std::mutex m_;
+  int value_{};
+public:
+  explicit IntMutex(int v) : value_(v) {}
+  void set(int v) {
+    std::scoped_lock guard(m_);
+    value_ = v;
+  }
+  void add(int v) {
+    std::scoped_lock guard(m_);
+    value_ += v;
+  }
+  int get() {
+    std::scoped_lock guard(m_);
+    return value_;
+  }
+};
 
-#include <std2.h>
-
-#include <cstdio>
-
-#include "helpers.h"
-
-int add(std2::arc<std2::mutex<int>> mtx, int x, int y) safe
-{
+int add(std::shared_ptr<IntMutex> mtx, int x, int y) {
   auto z = x + y;
-  int^ r;
-  {
-    auto guard = mtx->lock();
-    r = mut guard.borrow();
-    *r = z;
-  }
-  drp mtx;
+  mtx->set(z);
   return z;
 }
 
-struct send_callable
-{
-  int x_;
-
-  send_callable() safe
-    : x_{42}
-  {}
-
-  int operator()(self, int x) noexcept safe {
-    self.x_ = 24;
-    return self.x_ + x;
+struct send_callable {
+  int x_ = 42;
+  int operator()(int x) {
+    x_ = 24;
+    return x_ + x;
   }
 };
 
-static_assert(send_callable~is_send);
-
-struct [[unsafe::send(false)]] nonsend_callable
-{
-  int x_;
-
-  nonsend_callable() safe
-    : x_{42}
-  {}
-
-  int operator()(self, int x) noexcept safe {
-    self.x_ = 24;
-    return self.x_ + x;
-  }
-};
-
-void thread_constructor() safe
-{
-  std2::arc<std2::mutex<int>> mtx{std2::mutex(1337)};
-
-  static_assert(decltype(add)~is_send);
-  static_assert(std2::mutex<int>~is_send);
-  static_assert(std2::mutex<int>~is_sync);
-  static_assert(std2::arc<std2::mutex<int>>~is_send);
-  static_assert(std2::arc<std2::mutex<int>>~is_sync);
-
+void thread_constructor() {
+  std::shared_ptr<IntMutex> mtx = std::make_shared<IntMutex>(1337);
   {
-    std2::thread t(add, cpy mtx, 1, 2);
-
-    int r = *mtx->lock();
+    std::jthread t(add, mtx, 1, 2);
+    int r = mtx->get();
     if (r != 1337) assert_eq(r, 1 + 2);
-
-    t rel.join();
+    t.join();
   }
-
-  // test detachment on drop
   {
-    std2::thread t(add, cpy mtx, 1, 2);
-    unsafe { std::this_thread::sleep_for(std::chrono::milliseconds(250)); }
+    std::jthread t(add, mtx, 1, 2);
+    std::this_thread::sleep_for(std::chrono::milliseconds(250));
+    t.detach();
   }
-
   {
-    std2::thread t(add, cpy mtx, 2, 1);
+    std::jthread t(add, mtx, 2, 1);
+    t.detach();
   }
-
   {
-    std2::thread t(send_callable{}, 24);
-    t rel.join();
+    std::jthread t(send_callable{}, 24);
+    t.join();
   }
+  std::this_thread::sleep_for(std::chrono::seconds(1));
+}
 
-  // throw a sleep in here so that detached threads run to completion (hopefully)
-  // and then valgrind won't complain about any mem leaks
-  unsafe { std::this_thread::sleep_for(std::chrono::seconds(1)); }
+void adder(std::shared_ptr<IntMutex> m) {
+  std::this_thread::sleep_for(std::chrono::milliseconds(250));
+  for (int i = 0; i < 10'000; ++i)
+    m->add(1);
 }
 
-static_assert(std2::mutex<send_callable>~is_send);
-static_assert(std2::mutex<send_callable>~is_sync);
-static_assert(!std2::mutex<nonsend_callable>~is_send);
-static_assert(!std2::mutex<nonsend_callable>~is_sync);
-
-void adder(std2::arc<std2::mutex<int>> m) safe
-{
-  unsafe { std::this_thread::sleep_for(std::chrono::milliseconds(250)); }
-  for (int i = 0; i < 10'000; ++i) {
-    auto guard = m->lock();
-    int^ x = mut guard.borrow();
-    *x += 1;
-  }
-  drp m;
-};
-
-void mutex_test() safe
-{
-  std2::vector<std2::thread> threads = {};
-  std2::arc<std2::mutex<int>> sp{std2::mutex(0)};
-
+void mutex_test() {
+  std::vector<std::jthread> threads = {};
+  std::shared_ptr<IntMutex> sp = std::make_shared<IntMutex>(0);
   int const num_threads = 8;
-  for (int i = 0; i < num_threads; ++i) {
-    threads^.push_back(std2::thread(adder, cpy sp));
-  }
-
-  for(std2::thread t : rel threads) {
-    t rel.join();
-  }
-
-  int const val = *sp->lock()^.borrow();
+  for (int i = 0; i < num_threads; ++i)
+    threads.push_back(std::jthread(adder, sp));
+  for (std::jthread& t : threads)
+    t.join();
+  int const val = sp->get();
   auto const expected = num_threads * 10'000;
   assert_eq(val, expected);
 }
 
-void shared_mutex_test() safe
-{
-  using value_type = std2::box<int>;
-  using mutex_type = std2::shared_mutex<value_type>;
+class BoxSharedMutex {
+  std::shared_mutex m_;
+  std::unique_ptr<int> value_;
+public:
+  explicit BoxSharedMutex(int v) : value_(std::make_unique<int>(v)) {}
+  void increment() {
+    std::unique_lock guard(m_);
+    *value_ += 1;
+  }
+  int read() {
+    std::shared_lock guard(m_);
+    return *value_;
+  }
+};
 
-  static_assert(mutex_type~is_send);
-  static_assert(mutex_type~is_sync);
+constexpr int num_iters = 10'000;
+constexpr int num_writer_threads = 4;
+constexpr int num_reader_threads = 8;
+constexpr int value = num_writer_threads * num_iters;
 
-  static int const num_iters = 10'000;
-  static int const num_writer_threads = 4;
-  static int const num_reader_threads = 8;
-  static int const value = num_writer_threads * num_iters;
-
-  std2::vector<std2::thread> threads = {};
-  std2::arc<mutex_type> sp{mutex_type(std2::box(0))};
-
-  using fn_type = void(*)(std2::arc<mutex_type>) safe;
-
-  auto writer = [](std2::arc<mutex_type> sp) safe {
-    unsafe { std::this_thread::sleep_for(std::chrono::milliseconds(250)); }
-
+void shared_mutex_test() {
+  std::vector<std::jthread> threads = {};
+  std::shared_ptr<BoxSharedMutex> sp = std::make_shared<BoxSharedMutex>(0);
+  auto writer = [](std::shared_ptr<BoxSharedMutex> sp) {
+    std::this_thread::sleep_for(std::chrono::milliseconds(250));
     for (int i = 0; i < num_iters; ++i) {
-      unsafe { std::this_thread::yield(); }
-
-      auto guard = sp->lock();
-      value_type^ v = mut guard.borrow();
-      mut *v.borrow() += 1;
+      std::this_thread::yield();
+      sp->increment();
     }
-
-    drp sp;
   };
-
-  auto reader = [](std2::arc<mutex_type> sp) safe {
-    unsafe { std::this_thread::sleep_for(std::chrono::milliseconds(250)); }
-
+  auto reader = [](std::shared_ptr<BoxSharedMutex> sp) {
+    std::this_thread::sleep_for(std::chrono::milliseconds(250));
     int v = 0;
     do {
-      unsafe { std::this_thread::yield(); }
-
-      auto guard = sp->lock_shared();
-      value_type const^ v2 = *guard;
-      v = **v2;
-    } while(v < value);
-
-    drp sp;
+      std::this_thread::yield();
+      v = sp->read();
+    } while (v < value);
   };
-
-  unsafe { fn_type fp1 = +writer; }
-  unsafe { fn_type fp2 = +reader; }
-
-  for (int i = 0; i < num_writer_threads; ++i) {
-    mut threads.push_back(std2::thread(fp1, cpy sp));
-  }
-
-  for (int i = 0; i < num_reader_threads; ++i) {
-    mut threads.push_back(std2::thread(fp2, cpy sp));
-  }
-
-  for (std2::thread t : rel threads) {
-    t rel.join();
-  }
-
-  assert_eq(**sp->lock_shared(), value);
+  for (int i = 0; i < num_writer_threads; ++i)
+    threads.push_back(std::jthread(writer, sp));
+  for (int i = 0; i < num_reader_threads; ++i)
+    threads.push_back(std::jthread(reader, sp));
+  for (std::jthread& t : threads)
+    t.join();
+  assert_eq(sp->read(), value);
 }
 
-int main() safe
-{
+int main() {
   thread_constructor();
   mutex_test();
   shared_mutex_test();
```
