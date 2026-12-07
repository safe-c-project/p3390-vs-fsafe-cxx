# 30. 2.2.3 Initializer lists

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)).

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

**Result:** we reject a bug Circle compiles unchecked (legacy code).

This excerpt of 29 assigns braced lists to std::initializer_list variables, whose backing arrays die at the end of each statement. Circle compiles this legacy code unchecked; we refuse it by the ban on variables of a class type that holds a borrow (initializer_list<string_view>), not by tracking the dead backing array.

## Original

```cpp
  // initializer lists holds dangling pointers into backing array.
  initlist1 = { s, s, s, s };
  initlist2 = { t, t, t, t };
```

## -fsafe-cxx version (rejects)

```cpp
// Circle 30: the two assignments from 29, where each braced list's backing array dies at the end
// of the statement and leaves the initializer_list dangling.
#include <initializer_list>
#include <string>
#include <string_view>

int main() {
  std::initializer_list<std::string_view> initlist1;
  std::initializer_list<std::string_view> initlist2;

  std::string s = "Hello";
  std::string t = "World";

  // initializer lists holds dangling pointers into backing array.
  initlist1 = {s, s, s, s};
  initlist2 = {t, t, t, t};
}
```

Compiler output:

```text
ours.cpp:8:43: error: a variable whose type holds a borrow inside a class is not allowed in Safe C++; keep the reference, view or iterator in a variable of its own
    8 |   std::initializer_list<std::string_view> initlist1;
      |                                           ^
ours.cpp:8:43: error: a temporary of a class that holds a borrow is not allowed in Safe C++; the checker cannot follow the borrow inside it; pass the reference, view or iterator itself
ours.cpp:9:43: error: a variable whose type holds a borrow inside a class is not allowed in Safe C++; keep the reference, view or iterator in a variable of its own
    9 |   std::initializer_list<std::string_view> initlist2;
      |                                           ^
ours.cpp:9:43: error: a temporary of a class that holds a borrow is not allowed in Safe C++; the checker cannot follow the borrow inside it; pass the reference, view or iterator itself
ours.cpp:15:15: error: an initializer list of references, views or iterators is not allowed in Safe C++; pass them one by one, or put owned values in the list
   15 |   initlist1 = {s, s, s, s};
      |               ^
ours.cpp:16:15: error: an initializer list of references, views or iterators is not allowed in Safe C++; pass them one by one, or put owned values in the list
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,3 +1,17 @@
+// Circle 30: the two assignments from 29, where each braced list's backing array dies at the end
+// of the statement and leaves the initializer_list dangling.
+#include <initializer_list>
+#include <string>
+#include <string_view>
+
+int main() {
+  std::initializer_list<std::string_view> initlist1;
+  std::initializer_list<std::string_view> initlist2;
+
+  std::string s = "Hello";
+  std::string t = "World";
+
   // initializer lists holds dangling pointers into backing array.
-  initlist1 = { s, s, s, s };
-  initlist2 = { t, t, t, t };
\ No newline at end of file
+  initlist1 = {s, s, s, s};
+  initlist2 = {t, t, t, t};
+}
```
