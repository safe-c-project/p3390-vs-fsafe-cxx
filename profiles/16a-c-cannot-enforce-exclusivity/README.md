# 16a. 5.1 C++ cannot enforce exclusivity

From Sean Baxter's [Why Safety Profiles Failed](https://www.circle-lang.org/draft-profiles.html); the reference verdict is the one the paper says a sound checker must give.

| | Baxter's verdict | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | accepts |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** same verdict.

Shared borrows of vec[0] and vec[1]; accepted, as in Circle.

## Original

```cpp
void f3(const int^ x, const int^ y) safe;

int main() safe {
  std2::vector<int> vec { };

  // Okay.
  f3(vec[0], vec[1]);

  // Ill-formed: mutable borrow of vec between its mutable borrow and its use.
  f3(mut vec[0], mut vec[1]);
}
```

## -fsafe-cxx version (accepts)

```cpp
// Baxter 16, first call: shared borrows of two elements; Circle accepts.
#include <vector>
void f3(const int& x, const int& y) {}
int main() {
  std::vector<int> vec{1, 2};
  f3(vec[0], vec[1]);
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,11 +1,7 @@
-void f3(const int^ x, const int^ y) safe;
-
-int main() safe {
-  std2::vector<int> vec { };
-
-  // Okay.
+// Baxter 16, first call: shared borrows of two elements; Circle accepts.
+#include <vector>
+void f3(const int& x, const int& y) {}
+int main() {
+  std::vector<int> vec{1, 2};
   f3(vec[0], vec[1]);
-
-  // Ill-formed: mutable borrow of vec between its mutable borrow and its use.
-  f3(mut vec[0], mut vec[1]);
-}
\ No newline at end of file
+}
```
