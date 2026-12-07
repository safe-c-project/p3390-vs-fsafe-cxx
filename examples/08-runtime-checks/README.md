# 08. 1.5.4 Runtime checks

From the Safe C++ proposal, P3390 ([paper](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)).

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | panics | traps |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | warns |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | warns |

**Result:** same verdict.

out-of-bounds vector subscript; hardened libc++ traps, exit 133.

## Original

```cpp
#feature on safety
#include <std2.h>

int main() safe {
  std2::vector<int> vec { 1, 2, 3, 4 };
  size_t index = 10;

  // Panic on out-of-bounds vector subscript.
  int x = vec[index];
}
```

## -fsafe-cxx version (traps)

```cpp
// Circle 08: out-of-bounds vector subscript (Circle panics at run time).
#include <cstddef>
#include <vector>

int main() {
  std::vector<int> vec{1, 2, 3, 4};
  std::size_t index = 10;
  int x = vec[index];
  return x;
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,10 +1,10 @@
-#feature on safety
-#include <std2.h>
+// Circle 08: out-of-bounds vector subscript (Circle panics at run time).
+#include <cstddef>
+#include <vector>
 
-int main() safe {
-  std2::vector<int> vec { 1, 2, 3, 4 };
-  size_t index = 10;
-
-  // Panic on out-of-bounds vector subscript.
+int main() {
+  std::vector<int> vec{1, 2, 3, 4};
+  std::size_t index = 10;
   int x = vec[index];
-}
\ No newline at end of file
+  return x;
+}
```
