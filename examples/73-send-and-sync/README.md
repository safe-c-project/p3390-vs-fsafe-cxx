# 73. 2.7 send and sync

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.7 send and sync.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | declaration | accepts |

**Result:** no -fsafe-cxx form.

std2::thread's constructor requires F and Args to be send and to outlive /static. A library cannot state that in C++; our checker applies a fixed rule to std::jthread (a thread receives only what it owns), so a thread given an owned string is accepted and one given a reference to a local is refused.

**What Circle can say that -fsafe-cxx cannot:** A library-declared send and outlives-static requirement; ours is built into the checker for std::jthread only.

## Circle (from the proposal)

```cpp
class thread {
public:
  template<class F+, class ...Args+>
  thread/(where F: static, Args...: static)(F f, Args... args) safe
  requires(
    F~is_send &&
    (Args~is_send && ...) &&
    safe(mut f(rel args...)))
    : unsafe t_()
  { ... }
  ...
};
```

## -fsafe-cxx version (accepts)

```cpp
// Circle 73: std2::thread's constructor requires F and Args to be send and to outlive /static.
// A library cannot state that in C++; the checker applies a fixed rule to std::jthread instead.
#include <cstdio>
#include <string>
#include <thread>
#include <utility>

int main() {
  std::string s = "Hello";
  std::jthread t([](std::string s) { std::puts(s.c_str()); }, std::move(s));
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,12 +1,11 @@
-class thread {
-public:
-  template<class F+, class ...Args+>
-  thread/(where F: static, Args...: static)(F f, Args... args) safe
-  requires(
-    F~is_send &&
-    (Args~is_send && ...) &&
-    safe(mut f(rel args...)))
-    : unsafe t_()
-  { ... }
-  ...
-};
\ No newline at end of file
+// Circle 73: std2::thread's constructor requires F and Args to be send and to outlive /static.
+// A library cannot state that in C++; the checker applies a fixed rule to std::jthread instead.
+#include <cstdio>
+#include <string>
+#include <thread>
+#include <utility>
+
+int main() {
+  std::string s = "Hello";
+  std::jthread t([](std::string s) { std::puts(s.c_str()); }, std::move(s));
+}
```
