# 68. 2.6 Interior mutability

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.6 Interior mutability.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | accepts |

**Result:** same verdict as Circle.

Threads share a mutex-protected string via a shared owner and append under the lock; arc<mutex<string>> maps to shared_ptr to a monitor class.

## Circle (from the proposal)

```cpp
void entry_point(arc<mutex<string>> data, int thread_id) safe {
  auto lock_guard = data->lock();
  string^ s = mut lock_guard.borrow();
  s.append("🔥");
  println(*s);
}
```

## -fsafe-cxx version (accepts)

```cpp
// Example 68: threads share a mutex-protected string through a shared owner, lock, append, print.
// std2::arc<std2::mutex<string>> maps to std::shared_ptr to a monitor class (the std:: idiom our rules accept).
#include <cstdio>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

class LockedString {
  std::mutex m_;
  std::string s_;

public:
  void append_and_print() {
    std::scoped_lock lock(m_);
    s_.append("!");
    std::puts(s_.c_str());
  }
};

void entry_point(std::shared_ptr<LockedString> data, int thread_id) {
  (void)thread_id;
  data->append_and_print();
}

int main() {
  auto shared = std::make_shared<LockedString>();
  std::vector<std::jthread> threads;
  for (int i = 0; i < 4; ++i)
    threads.emplace_back(entry_point, shared, i);
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,6 +1,32 @@
-void entry_point(arc<mutex<string>> data, int thread_id) safe {
-  auto lock_guard = data->lock();
-  string^ s = mut lock_guard.borrow();
-  s.append("🔥");
-  println(*s);
-}
\ No newline at end of file
+// Example 68: threads share a mutex-protected string through a shared owner, lock, append, print.
+// std2::arc<std2::mutex<string>> maps to std::shared_ptr to a monitor class (the std:: idiom our rules accept).
+#include <cstdio>
+#include <memory>
+#include <mutex>
+#include <string>
+#include <thread>
+#include <vector>
+
+class LockedString {
+  std::mutex m_;
+  std::string s_;
+
+public:
+  void append_and_print() {
+    std::scoped_lock lock(m_);
+    s_.append("!");
+    std::puts(s_.c_str());
+  }
+};
+
+void entry_point(std::shared_ptr<LockedString> data, int thread_id) {
+  (void)thread_id;
+  data->append_and_print();
+}
+
+int main() {
+  auto shared = std::make_shared<LockedString>();
+  std::vector<std::jthread> threads;
+  for (int i = 0; i < 4; ++i)
+    threads.emplace_back(entry_point, shared, i);
+}
```
