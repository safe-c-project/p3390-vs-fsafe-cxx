# 70. 2.7 send and sync

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.7 send and sync.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | declaration | accepts |

**Result:** no -fsafe-cxx form.

std2::arc is send and sync exactly when T is both, and gives out only const borrows. The closest C++, std::shared_ptr<const T> passed to a std::jthread, is accepted by our fixed thread rule (a shared_ptr<T> that is changed is refused).

**What Circle can say that -fsafe-cxx cannot:** Thread-safety properties that a type declares and that follow from its template arguments.

## Circle (from the proposal)

```cpp
template<class T+>
class [[
  unsafe::send(T~is_send && T~is_sync),
  unsafe::sync(T~is_send && T~is_sync)
]] arc;
```

## -fsafe-cxx version (accepts)

```cpp
// Circle 70: std2::arc is send and sync when T is both; it hands out only const borrows.
// Closest C++: std::shared_ptr<const T>, which our fixed thread rule lets a thread receive.
#include <cstdio>
#include <memory>
#include <string>
#include <thread>

void entry_point(std::shared_ptr<const std::string> s) { std::puts(s->c_str()); }

int main() {
  auto s = std::make_shared<const std::string>(std::string("Hello"));
  std::jthread t(entry_point, s);
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,5 +1,13 @@
-template<class T+>
-class [[
-  unsafe::send(T~is_send && T~is_sync),
-  unsafe::sync(T~is_send && T~is_sync)
-]] arc;
\ No newline at end of file
+// Circle 70: std2::arc is send and sync when T is both; it hands out only const borrows.
+// Closest C++: std::shared_ptr<const T>, which our fixed thread rule lets a thread receive.
+#include <cstdio>
+#include <memory>
+#include <string>
+#include <thread>
+
+void entry_point(std::shared_ptr<const std::string> s) { std::puts(s->c_str()); }
+
+int main() {
+  auto s = std::make_shared<const std::string>(std::string("Hello"));
+  std::jthread t(entry_point, s);
+}
```
