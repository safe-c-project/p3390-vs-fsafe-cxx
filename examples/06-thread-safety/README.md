# 06. 1.5.3 Thread safety

From the Safe C++ proposal, P3390 ([paper](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)).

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

false positive: shared_ptr to a mutex+string struct, every access locked; monitor-class rewrite ours-monitor.cpp is accepted and runs; sabotage ours-sabotage_monitor.cpp is rejected.

**Accepted rewrite:** [ours-monitor.cpp](ours-monitor.cpp). the shared struct becomes a monitor class: private mutex and string, one locked method that appends and prints. Safe Rust, on the original shape: accepts.

## Original

```cpp
#feature on safety
#include <std2.h>
#include <chrono>

using namespace std2;

// mutex is sync, so arc<mutex<string>> is send.
void entry_point(arc<mutex<string>> data, int thread_id) safe {
  // Lock the data through the mutex.
  // When lock_guard goes out of scope, the mutex is released.
  auto lock_guard = data->lock();

  // Get a mutable borrow to the string data. When lock_guard goes out of
  // scope, this becomes a dangling pointer. The borrow checker prevents
  // us from accessing through dangling pointers.
  string^ s = mut lock_guard.borrow();

  // Append a fire and print the new shared state.
  s.append("🔥");

  // Drop the lock before printing the shared state. This makes the borrow
  // `s` a "dangling pointer," in the sense that it depends on an expired
  // lifetime. That will raise a borrowck error on `println(*s)`, which
  // attempts to access shared state outside of the lock.
  // drp lock_guard;

  // Drop the data before printing shared state. This decrements arc's
  // reference count and could potentially free the string data. It
  // raises a borrowck error on `println(*s)` because the borrow on `data`
  // from `data->lock()` is kept live by the use of `println(*s)` via the
  // borrow `mut lock_guard.borrow()`.
  // drp data;

  // Print the updated shared state.
  println(*s);

  // Sleep 1s before returning.
  unsafe { std::this_thread::sleep_for(std::chrono::seconds(1)); }
}

int main() safe {
  // arc - Shared ownership.
  // mutex - Shared mutable access.
  arc<mutex<string>> shared_data(string("Hello world - "));

  // Launch 10 threads.
  vector<thread> threads { };
  for(int i : 10)
    mut threads.push_back(thread(entry_point, cpy shared_data, i));

  // The consuming into_iterator produced by `rel threads` lets us relocate
  // elements out of the vector for the consuming thread::join call.
  for(thread t : rel threads)
    t rel.join();
}
```

## Variant ours-monitor.cpp (accepts)

```cpp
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
```

## Variant ours-sabotage.cpp (rejects)

```cpp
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
```

Compiler output:

```text
ours-sabotage.cpp:10:14: error: a monitor field that is not private is not allowed in Safe C++; other code would reach it without the lock
   10 |   std::mutex m;
      |              ^
ours-sabotage.cpp:11:15: error: a monitor field that is not private is not allowed in Safe C++; other code would reach it without the lock
   11 |   std::string s;
      |               ^
ours-sabotage.cpp:17:50: error: a monitor field of another instance is not allowed in Safe C++; call a method on it, so its own lock is taken
   17 |     std::lock_guard<std::mutex> lock_guard(data->m);
      |                                                  ^
ours-sabotage.cpp:18:16: error: a monitor field of another instance is not allowed in Safe C++; call a method on it, so its own lock is taken
   18 |     s = &data->s;
      |                ^
```

## Variant ours-sabotage_monitor.cpp (rejects)

```cpp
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
```

Compiler output:

```text
ours-sabotage_monitor.cpp:15:22: error: a monitor method that returns a borrow or a shared object is not allowed in Safe C++; the borrow would outlive the lock; return an owned copy
   15 |   const std::string &append(std::string what) {
      |                      ^
1 error generated.
```

## -fsafe-cxx version (rejects)

```cpp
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
```

Compiler output:

```text
ours.cpp:20:14: error: a monitor field that is not private is not allowed in Safe C++; other code would reach it without the lock
   20 |   std::mutex m;
      |              ^
ours.cpp:21:15: error: a monitor field that is not private is not allowed in Safe C++; other code would reach it without the lock
   21 |   std::string s;
      |               ^
ours.cpp:25:48: error: a monitor field of another instance is not allowed in Safe C++; call a method on it, so its own lock is taken
   25 |   std::lock_guard<std::mutex> lock_guard(data->m);
      |                                                ^
ours.cpp:26:26: error: a monitor field of another instance is not allowed in Safe C++; call a method on it, so its own lock is taken
   26 |   std::string &s = data->s;
      |                          ^
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,55 +1,38 @@
-#feature on safety
-#include <std2.h>
+// Circle 06: ten threads share a string through arc<mutex<string>>, each appends under the lock.
+// C++ has no mutex<T>; the plain analog is shared_ptr to a struct holding a mutex and the string.
 #include <chrono>
+#include <cstdio>
+#include <memory>
+#include <mutex>
+#include <string>
+#include <thread>
+#include <vector>
 
-using namespace std2;
+// __unsafe is predefined under -fsafe-cxx; to other compilers it is nothing.
+#ifndef __SAFE_CXX__
+#define __unsafe
+#endif
 
-// mutex is sync, so arc<mutex<string>> is send.
-void entry_point(arc<mutex<string>> data, int thread_id) safe {
-  // Lock the data through the mutex.
-  // When lock_guard goes out of scope, the mutex is released.
-  auto lock_guard = data->lock();
+// Circle wraps this call in an unsafe block.
+__unsafe void sleep_1s() { std::this_thread::sleep_for(std::chrono::seconds(1)); }
 
-  // Get a mutable borrow to the string data. When lock_guard goes out of
-  // scope, this becomes a dangling pointer. The borrow checker prevents
-  // us from accessing through dangling pointers.
-  string^ s = mut lock_guard.borrow();
+struct Shared {
+  std::mutex m;
+  std::string s;
+};
 
-  // Append a fire and print the new shared state.
-  s.append("🔥");
-
-  // Drop the lock before printing the shared state. This makes the borrow
-  // `s` a "dangling pointer," in the sense that it depends on an expired
-  // lifetime. That will raise a borrowck error on `println(*s)`, which
-  // attempts to access shared state outside of the lock.
-  // drp lock_guard;
-
-  // Drop the data before printing shared state. This decrements arc's
-  // reference count and could potentially free the string data. It
-  // raises a borrowck error on `println(*s)` because the borrow on `data`
-  // from `data->lock()` is kept live by the use of `println(*s)` via the
-  // borrow `mut lock_guard.borrow()`.
-  // drp data;
-
-  // Print the updated shared state.
-  println(*s);
-
-  // Sleep 1s before returning.
-  unsafe { std::this_thread::sleep_for(std::chrono::seconds(1)); }
+void entry_point(std::shared_ptr<Shared> data, int thread_id) {
+  std::lock_guard<std::mutex> lock_guard(data->m);
+  std::string &s = data->s;
+  s.append("x");
+  std::printf("%s\n", s.c_str());
+  sleep_1s();
 }
 
-int main() safe {
-  // arc - Shared ownership.
-  // mutex - Shared mutable access.
-  arc<mutex<string>> shared_data(string("Hello world - "));
-
-  // Launch 10 threads.
-  vector<thread> threads { };
-  for(int i : 10)
-    mut threads.push_back(thread(entry_point, cpy shared_data, i));
-
-  // The consuming into_iterator produced by `rel threads` lets us relocate
-  // elements out of the vector for the consuming thread::join call.
-  for(thread t : rel threads)
-    t rel.join();
-}
\ No newline at end of file
+int main() {
+  auto shared_data = std::make_shared<Shared>();
+  shared_data->s = "Hello world - ";
+  std::vector<std::jthread> threads{};
+  for (int i = 0; i < 10; ++i)
+    threads.push_back(std::jthread(entry_point, shared_data, i));
+}
```
