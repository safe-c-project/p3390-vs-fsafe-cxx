# 71. 2.7 send and sync

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.7 send and sync.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | declaration | rejects |

**Result:** no -fsafe-cxx form.

std2::cell gives get/set through a const borrow and is declared sync(false). The closest C++ uses a mutable member behind const methods, which is refused.

**What Circle can say that -fsafe-cxx cannot:** Single-threaded interior mutability, marked so it cannot be shared across threads.

## Circle (from the proposal)

```cpp
template<class T+>
class [[unsafe::sync(false)]] cell;
```

## -fsafe-cxx version (rejects)

```cpp
// Circle 71: std2::cell gives get/set through a const borrow (interior mutability), declared sync(false).
// Closest C++: a mutable member behind const get/set.
#include <cstdio>
#include <utility>

template <class T> class cell {
  mutable T t_{};

public:
  T get() const { return t_; }
  void set(T t) const { t_ = std::move(t); }
};

int main() {
  const cell<int> c;
  c.set(5);
  std::printf("%d\n", c.get());
}
```

Compiler output:

```text
ours.cpp:7:13: error: a 'mutable' field is not allowed in Safe C++; const methods must not change the object
    7 |   mutable T t_{};
      |             ^
ours.cpp:15:19: note: in instantiation of template class 'cell<int>' requested here
   15 |   const cell<int> c;
      |                   ^
1 error generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,2 +1,18 @@
-template<class T+>
-class [[unsafe::sync(false)]] cell;
\ No newline at end of file
+// Circle 71: std2::cell gives get/set through a const borrow (interior mutability), declared sync(false).
+// Closest C++: a mutable member behind const get/set.
+#include <cstdio>
+#include <utility>
+
+template <class T> class cell {
+  mutable T t_{};
+
+public:
+  T get() const { return t_; }
+  void set(T t) const { t_ = std::move(t); }
+};
+
+int main() {
+  const cell<int> c;
+  c.set(5);
+  std::printf("%d\n", c.get());
+}
```
