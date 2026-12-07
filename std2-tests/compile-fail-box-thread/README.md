# compile-fail/box_thread. compile-fail

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | rejects | rejects |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** same verdict.

Ten threads append to one shared string. Circle rejects the box copy; the port copies a shared_ptr (unique_ptr copy is ill-formed) so the race is real; we reject the write through shared_ptr.

## Original

```cpp
#feature on safety
#include <std2.h>
#include <chrono>

using namespace std2;

void entry_point(box<string> data, int thread_id) safe {
  mut data->append("🔥");
  println(*data);
  unsafe { std::this_thread::sleep_for(std::chrono::milliseconds(10)); }
}

int main() safe {
  box<string> shared_data(string("Hello world - "));

  vector<thread> threads { };
  for(int i : 10)
    mut threads.push_back(thread(entry_point, cpy shared_data, i));
  
  for(thread t : rel threads)
    t rel.join();
}
```

## -fsafe-cxx version (rejects)

```cpp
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
```

Compiler output:

```text
ours.cpp:12:3: error: changing an object shared through std::shared_ptr is not allowed in Safe C++; use std::shared_ptr<const T>, or give the object one owner
   12 |   data->append("\xF0\x9F\x94\xA5");
      |   ^
ours.cpp:13:3: error: a global standard stream is not allowed in Safe C++; every thread shares its formatting state unlocked; use std::println, std::printf or std::puts
   13 |   std::cout << *data << "\n";
      |   ^
ours.cpp:13:16: error: changing an object shared through std::shared_ptr is not allowed in Safe C++; use std::shared_ptr<const T>, or give the object one owner
   13 |   std::cout << *data << "\n";
      |                ^
ours.cpp:17:76: error: a pointer, string literal or iterator forwarded to a constructor is not allowed in Safe C++; build the object first and pass it: v.push_back(std::string("ab")), not v.emplace_back("ab")
   17 |   std::shared_ptr<std::string> shared_data = std::make_shared<std::string>("Hello world - ");
      |                                                                            ^
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,22 +1,23 @@
-#feature on safety
-#include <std2.h>
+// Port of compile-fail/box_thread: every thread gets a copy of one owning pointer to a string
+// and appends to it. Circle rejects the copy of box (deleted). std::unique_ptr would also be
+// uncopyable, so the copy is made with std::shared_ptr, which makes the shared mutation (a data
+// race) reachable.
 #include <chrono>
-
-using namespace std2;
-
-void entry_point(box<string> data, int thread_id) safe {
-  mut data->append("🔥");
-  println(*data);
-  unsafe { std::this_thread::sleep_for(std::chrono::milliseconds(10)); }
+#include <iostream>
+#include <memory>
+#include <string>
+#include <thread>
+#include <vector>
+void entry_point(std::shared_ptr<std::string> data, int thread_id) {
+  data->append("\xF0\x9F\x94\xA5");
+  std::cout << *data << "\n";
+  std::this_thread::sleep_for(std::chrono::milliseconds(10));
 }
-
-int main() safe {
-  box<string> shared_data(string("Hello world - "));
-
-  vector<thread> threads { };
-  for(int i : 10)
-    mut threads.push_back(thread(entry_point, cpy shared_data, i));
-  
-  for(thread t : rel threads)
-    t rel.join();
-}
\ No newline at end of file
+int main() {
+  std::shared_ptr<std::string> shared_data = std::make_shared<std::string>("Hello world - ");
+  std::vector<std::jthread> threads;
+  for (int i = 0; i < 10; ++i)
+    threads.push_back(std::jthread(entry_point, shared_data, i));
+  for (std::jthread& t : threads)
+    t.join();
+}
```
