# 16b. 5.1 C++ cannot enforce exclusivity

From Sean Baxter's [Why Safety Profiles Failed](https://www.circle-lang.org/draft-profiles.html); the reference verdict is the one the paper says a sound checker must give.

| | Baxter's verdict | -fsafe-cxx |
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

Two mutable borrows of vec live at once (ported as int& params); refused like Circle, though distinct elements would not actually corrupt memory.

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

## -fsafe-cxx version (rejects)

```cpp
// Baxter 16, second call: two mutable borrows of vec live at once; Circle rejects.
// Circle's f3 still takes const int^; the plain C++ form of "mut" arguments is int&.
#include <vector>
void f3(int& x, int& y) {}
int main() {
  std::vector<int> vec{1, 2};
  f3(vec[0], vec[1]);
}
```

Compiler output:

```text
ours.cpp:7:14: error: an argument that overlaps a mutable reference argument is not allowed in Safe C++; pass the object once, or copy what the call needs first
    7 |   f3(vec[0], vec[1]);
      |              ^
1 error generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,11 +1,8 @@
-void f3(const int^ x, const int^ y) safe;
-
-int main() safe {
-  std2::vector<int> vec { };
-
-  // Okay.
+// Baxter 16, second call: two mutable borrows of vec live at once; Circle rejects.
+// Circle's f3 still takes const int^; the plain C++ form of "mut" arguments is int&.
+#include <vector>
+void f3(int& x, int& y) {}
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
