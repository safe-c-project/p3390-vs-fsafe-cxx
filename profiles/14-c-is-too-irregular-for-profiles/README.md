# 14. 5 C++ is too irregular for Profiles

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
| Profiles (per the paper) | rejects |

**Result:** same verdict.

int& value = m[1] after the temporary key dies; accepted, unlike Profiles.

## Original

```cpp
#include <map>

int main() {
  std::map<int, int> m;
  m[1] = 2;
  
  // Temporary 1 expires. Profiles considers `value` a dangling reference.
  int& value = m[1];

  // Profiles should flag this apparent use-after-free.
  value = 2;
}
```

## -fsafe-cxx version (accepts)

```cpp
// Baxter 14: m[1] result is bound to m, not the temporary 1; safe.
#include <map>
int main() {
  std::map<int, int> m;
  m[1] = 2;
  int& value = m[1];
  value = 2;
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,12 +1,8 @@
+// Baxter 14: m[1] result is bound to m, not the temporary 1; safe.
 #include <map>
-
 int main() {
   std::map<int, int> m;
   m[1] = 2;
-  
-  // Temporary 1 expires. Profiles considers `value` a dangling reference.
   int& value = m[1];
-
-  // Profiles should flag this apparent use-after-free.
   value = 2;
-}
\ No newline at end of file
+}
```
