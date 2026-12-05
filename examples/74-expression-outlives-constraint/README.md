# 74. 2.8.1 expression-outlives-constraint

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.8.1 expression-outlives-constraint.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | not-code | accepts |

**Result:** no -fsafe-cxx form.

A proposed expression-outlives-constraint, not implemented in Circle, that ties make_box's result to the lifetimes of the arguments that construct T. The closest C++ forwarding factory has no such constraint and is accepted; making a box that holds a borrow is refused by our ban on owners that hold borrows.

**What Circle can say that -fsafe-cxx cannot:** A constraint that relates a variadic factory's result lifetimes to the arguments it forwards.

## Circle (from the proposal)

```cpp
template<typename T+, typename... Ts+>
box<T> make_box(Ts... args) safe where(T:T(rel args...));
```

## -fsafe-cxx version (accepts)

```cpp
// Circle 74 (proposed): make_box where(T:T(rel args...)) ties the result's lifetimes to the arguments
// that build T. We have no such constraint; the closest is a plain forwarding factory.
#include <cstdio>
#include <memory>
#include <string>
#include <utility>

template <typename T, typename... Ts> std::unique_ptr<T> make_box(Ts... args) {
  return std::make_unique<T>(std::move(args)...);
}

int main() {
  auto b = make_box<std::string>(std::string("hi"));
  std::puts(b->c_str());
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,2 +1,15 @@
-template<typename T+, typename... Ts+>
-box<T> make_box(Ts... args) safe where(T:T(rel args...));
\ No newline at end of file
+// Circle 74 (proposed): make_box where(T:T(rel args...)) ties the result's lifetimes to the arguments
+// that build T. We have no such constraint; the closest is a plain forwarding factory.
+#include <cstdio>
+#include <memory>
+#include <string>
+#include <utility>
+
+template <typename T, typename... Ts> std::unique_ptr<T> make_box(Ts... args) {
+  return std::make_unique<T>(std::move(args)...);
+}
+
+int main() {
+  auto b = make_box<std::string>(std::string("hi"));
+  std::puts(b->c_str());
+}
```
