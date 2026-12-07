# T1. Fearless concurrency (Sean Baxter on X, 12 April 2024)

From the Safe C++ proposal, P3390 ([paper](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)).

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | accepts |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | warns |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** expressed differently, same verdict.

Not from the proposal: Baxter's demo that shared_ptr<mutex<T>> in Circle is Rust's Arc<Mutex<T>>. With `drop lock_guard;` uncommented, Circle rejects println(*s) (use of *s depends on expired loan). In -fsafe-cxx the same program is a generic MutexProtected<T> that hands the data to a callback while the lock is held (ours.cpp, runs and prints the same triangle of fires); a borrow leaking out of the callback is refused (ours-leak.cpp), and a hand-written monitor class also works (ours-monitor.cpp). As Baxter put it in the thread, the borrow checker takes the place of the callback.

## Original

```cpp
#feature on safety
#include "std2.h"
#include <unistd.h>

using namespace std2;

void entry_point(shared_ptr<mutex<string>> data, int thread_id) safe {
  // Lock the data through the mutex.
  // When lock_guard goes out of scope, the mutex is released.
  auto lock_guard = data->lock();

  // Get a mutable borrow to the string data. When lock_guard goes out of
  // scope, this becomes a dangling pointer. The borrow checker prevents
  // us from accessing through dangling pointers.
  string^ s = lock_guard^.borrow();

  // Append a fire and print the new shared state.
  (*s)^.append("🔥");

  // Drop the lock before printing the shared state. This makes the borrow
  // `s` a "dangling pointer," in the sense that it depends on an expired
  // lifetime. That will raise a borrowck error on `println(*s)`, which
  // attempts to access shared state outside of the lock.
  // drop lock_guard;

  // Print the updated shared state.
  println(*s);

  // Sleep 1s before returning.
  unsafe sleep(1);
}

int main() safe {
  auto shared_data = shared_ptr<mutex<string>>::make(string("Hello world - "));

  vector<thread> threads { };

  // Launch all threads.
  const int num_threads = 15;
  for(int i : num_threads)
    threads^.push_back(thread(&entry_point, copy shared_data, i));

  // Join all threads.
  for(thread^ t : ^threads)
    (*t)^.join();
}
```

## Variant ours-leak.cpp (rejects)

```cpp
#include <mutex>
#include <string>
#include <string_view>

template <class T> class MutexProtected {
  std::mutex m_{};
  T value_{};

public:
  template <class F> void with_lock(F f) {
    std::lock_guard<std::mutex> lock(m_);
    f(value_);
  }
};

int main() {
  MutexProtected<std::string> data;
  std::string_view leaked;
  // The borrow escapes the callback, so it outlives the lock.
  data.with_lock([&](std::string &s) { leaked = s; });
  return (int)leaked.size();
}
```

Compiler output:

```text
ours-leak.cpp:20:40: error: a lambda that borrows and may outlive the call is not allowed in Safe C++; capture by value, or pass the lambda straight to a standard algorithm or a [[clang::noescape]] parameter
   20 |   data.with_lock([&](std::string &s) { leaked = s; });
      |                                        ^
ours-leak.cpp:10:39: error: a monitor method parameter another thread may still reach is not allowed in Safe C++; pass owned values (by value), an atomic, a monitor or std::shared_ptr<const T>
   10 |   template <class F> void with_lock(F f) {
      |                                       ^
ours-leak.cpp:20:8: note: in instantiation of function template specialization 'MutexProtected<std::string>::with_lock<(lambda at ours-leak.cpp:20:18)>' requested here
   20 |   data.with_lock([&](std::string &s) { leaked = s; });
      |        ^
2 errors generated.
```

## Variant ours-monitor.cpp (accepts)

```cpp
#include <memory>
#include <mutex>
#include <print>
#include <string>
#include <thread>
#include <vector>

// A monitor class: the string is private and every method locks first, so no
// thread can reach it without the lock.
class SharedString {
  std::mutex m_{};
  std::string s_{};

public:
  explicit SharedString(std::string s) : s_(std::move(s)) {}
  void append_and_print(std::string tail) {
    std::lock_guard<std::mutex> lock(m_);
    s_ += tail;
    std::println("{}", s_);
  }
};

int main() {
  auto shared_data = std::make_shared<SharedString>(std::string("Hello world - "));
  std::vector<std::jthread> threads;
  for (int i = 0; i < 15; i++)
    threads.emplace_back([shared_data] { shared_data->append_and_print("🔥"); });
}
```

## -fsafe-cxx version (accepts)

```cpp
#include <memory>
#include <mutex>
#include <print>
#include <string>
#include <thread>
#include <vector>

// Generic: the value is reachable only inside with_lock's callback, while the
// lock is held (Formlabs' MutexProtected<T>, Rust's Mutex<T> with a closure).
template <class T> class MutexProtected {
  std::mutex m_{};
  T value_{};

public:
  explicit MutexProtected(T v) : value_(std::move(v)) {}
  template <class F> void with_lock(F f) {
    std::lock_guard<std::mutex> lock(m_);
    f(value_);
  }
};

int main() {
  auto data = std::make_shared<MutexProtected<std::string>>(std::string("Hello world - "));
  std::vector<std::jthread> threads;
  for (int i = 0; i < 15; i++)
    threads.emplace_back([data] {
      data->with_lock([](std::string &s) {
        s += "🔥";
        std::println("{}", s);
      });
    });
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,46 +1,32 @@
-#feature on safety
-#include "std2.h"
-#include <unistd.h>
+#include <memory>
+#include <mutex>
+#include <print>
+#include <string>
+#include <thread>
+#include <vector>
 
-using namespace std2;
+// Generic: the value is reachable only inside with_lock's callback, while the
+// lock is held (Formlabs' MutexProtected<T>, Rust's Mutex<T> with a closure).
+template <class T> class MutexProtected {
+  std::mutex m_{};
+  T value_{};
 
-void entry_point(shared_ptr<mutex<string>> data, int thread_id) safe {
-  // Lock the data through the mutex.
-  // When lock_guard goes out of scope, the mutex is released.
-  auto lock_guard = data->lock();
+public:
+  explicit MutexProtected(T v) : value_(std::move(v)) {}
+  template <class F> void with_lock(F f) {
+    std::lock_guard<std::mutex> lock(m_);
+    f(value_);
+  }
+};
 
-  // Get a mutable borrow to the string data. When lock_guard goes out of
-  // scope, this becomes a dangling pointer. The borrow checker prevents
-  // us from accessing through dangling pointers.
-  string^ s = lock_guard^.borrow();
-
-  // Append a fire and print the new shared state.
-  (*s)^.append("🔥");
-
-  // Drop the lock before printing the shared state. This makes the borrow
-  // `s` a "dangling pointer," in the sense that it depends on an expired
-  // lifetime. That will raise a borrowck error on `println(*s)`, which
-  // attempts to access shared state outside of the lock.
-  // drop lock_guard;
-
-  // Print the updated shared state.
-  println(*s);
-
-  // Sleep 1s before returning.
-  unsafe sleep(1);
+int main() {
+  auto data = std::make_shared<MutexProtected<std::string>>(std::string("Hello world - "));
+  std::vector<std::jthread> threads;
+  for (int i = 0; i < 15; i++)
+    threads.emplace_back([data] {
+      data->with_lock([](std::string &s) {
+        s += "🔥";
+        std::println("{}", s);
+      });
+    });
 }
-
-int main() safe {
-  auto shared_data = shared_ptr<mutex<string>>::make(string("Hello world - "));
-
-  vector<thread> threads { };
-
-  // Launch all threads.
-  const int num_threads = 15;
-  for(int i : num_threads)
-    threads^.push_back(thread(&entry_point, copy shared_data, i));
-
-  // Join all threads.
-  for(thread^ t : ^threads)
-    (*t)^.join();
-}
```
