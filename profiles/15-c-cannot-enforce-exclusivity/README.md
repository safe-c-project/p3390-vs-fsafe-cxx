# 15. 5.1 C++ cannot enforce exclusivity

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

f1(vec[0], vec[1]) with const int& params via non-const operator[]; accepted (we judge the parameter type, not the overload picked).

## Original

```cpp
void f1(const int& x, const int& y);

void f2(std::vector<int> vec) {
  // The mutable overload of operator[] is called here.
  f1(vec[0], vec[1]);
}
```

## -fsafe-cxx version (accepts)

```cpp
// Baxter 15: two non-const operator[] calls feed const int& params; safe.
#include <vector>
void f1(const int& x, const int& y) {}
void f2(std::vector<int> vec) {
  f1(vec[0], vec[1]);
}
int main() { f2({1, 2}); }
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,6 +1,7 @@
-void f1(const int& x, const int& y);
-
+// Baxter 15: two non-const operator[] calls feed const int& params; safe.
+#include <vector>
+void f1(const int& x, const int& y) {}
 void f2(std::vector<int> vec) {
-  // The mutable overload of operator[] is called here.
   f1(vec[0], vec[1]);
-}
\ No newline at end of file
+}
+int main() { f2({1, 2}); }
```
