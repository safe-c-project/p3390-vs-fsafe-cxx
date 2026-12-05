# 72. 2.7 send and sync

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.7 send and sync.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | declaration | accepts |

**Result:** no -fsafe-cxx form.

std2::mutex<T> is send and sync when T is send. Our closest form is a generic monitor class shared through std::shared_ptr with a std::jthread, which is accepted; the monitor rule does not depend on T, and a type with thread affinity cannot say so.

**What Circle can say that -fsafe-cxx cannot:** Thread-safety properties of a wrapper that follow from its element type.

## Circle (from the proposal)

```cpp
template<class T+>
class [[
  unsafe::send(T~is_send),
  unsafe::sync(T~is_send)
]] mutex;
```

## -fsafe-cxx version (accepts)

```cpp
// Circle 72: std2::mutex<T> is send and sync when T is send.
// Closest C++: a generic monitor class (mutex field, private data, lock at the start of each method).
#include <cstdio>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>

template <class T> class locked {
  std::mutex m_;
  T data_{};

public:
  void set(T v) {
    std::scoped_lock lock(m_);
    data_ = std::move(v);
  }
  T get() {
    std::scoped_lock lock(m_);
    return data_;
  }
};

void entry_point(std::shared_ptr<locked<std::string>> data) { data->set("Hello"); }

int main() {
  auto data = std::make_shared<locked<std::string>>();
  {
    std::jthread t(entry_point, data);
  }
  std::puts(data->get().c_str());
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,5 +1,33 @@
-template<class T+>
-class [[
-  unsafe::send(T~is_send),
-  unsafe::sync(T~is_send)
-]] mutex;
\ No newline at end of file
+// Circle 72: std2::mutex<T> is send and sync when T is send.
+// Closest C++: a generic monitor class (mutex field, private data, lock at the start of each method).
+#include <cstdio>
+#include <memory>
+#include <mutex>
+#include <string>
+#include <thread>
+#include <utility>
+
+template <class T> class locked {
+  std::mutex m_;
+  T data_{};
+
+public:
+  void set(T v) {
+    std::scoped_lock lock(m_);
+    data_ = std::move(v);
+  }
+  T get() {
+    std::scoped_lock lock(m_);
+    return data_;
+  }
+};
+
+void entry_point(std::shared_ptr<locked<std::string>> data) { data->set("Hello"); }
+
+int main() {
+  auto data = std::make_shared<locked<std::string>>();
+  {
+    std::jthread t(entry_point, data);
+  }
+  std::puts(data->get().c_str());
+}
```
