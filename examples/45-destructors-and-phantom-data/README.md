# 45. 2.2.9 Destructors and phantom data

From the Safe C++ proposal, P3390 ([paper](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)).

| | Circle | -fsafe-cxx |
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

A vector of borrows outlives the borrowed string but is only destroyed, never read: safe, and accepted by both. Since containers of views are tracked (safe-c #62), destroying the vector is not a use of its elements; reading one after the string dies is still rejected.

## Original

```cpp
#feature on safety
#include <std2.h>

int main() safe {
  std2::vector<const int^> vec { };
  {
    int x = 101;
    mut vec.push_back(x);
  }

  // Okay. vec has dangling borrows, but passes the drop check.
  drp vec;
}
```

## -fsafe-cxx version (accepts)

```cpp
// Example 45: a vector of borrows outlives the borrowed local, then is only destroyed (never read).
// std::string_view stands in for std2's const int^ (std::reference_wrapper and &x are refused for other reasons).
#include <string>
#include <string_view>
#include <vector>

int main() {
  std::vector<std::string_view> vec{};
  {
    std::string x = "a string too long for the small-string buffer";
    vec.push_back(x);
  }
  // vec holds a dangling borrow but is only destroyed here.
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,13 +1,14 @@
-#feature on safety
-#include <std2.h>
+// Example 45: a vector of borrows outlives the borrowed local, then is only destroyed (never read).
+// std::string_view stands in for std2's const int^ (std::reference_wrapper and &x are refused for other reasons).
+#include <string>
+#include <string_view>
+#include <vector>
 
-int main() safe {
-  std2::vector<const int^> vec { };
+int main() {
+  std::vector<std::string_view> vec{};
   {
-    int x = 101;
-    mut vec.push_back(x);
+    std::string x = "a string too long for the small-string buffer";
+    vec.push_back(x);
   }
-
-  // Okay. vec has dangling borrows, but passes the drop check.
-  drp vec;
-}
\ No newline at end of file
+  // vec holds a dangling borrow but is only destroyed here.
+}
```
