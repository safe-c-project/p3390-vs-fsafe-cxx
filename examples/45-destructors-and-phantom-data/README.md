# 45. 2.2.9 Destructors and phantom data

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.2.9 Destructors and phantom data.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | rejects |

**Result:** we reject safe code.

Vector of borrows outlives its referent but is only destroyed, which is safe; we refuse any container element that holds a borrow, so this is a by-design false positive (string_view stands in for const int^).

## Circle (from the proposal)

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

## -fsafe-cxx version (rejects)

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

Compiler output:

```text
ours.cpp:8:33: error: a variable whose type holds a borrow inside a class is not allowed in Safe C++; keep the reference, view or iterator in a variable of its own
    8 |   std::vector<std::string_view> vec{};
      |                                 ^
ours.cpp:8:33: error: a temporary of a class that holds a borrow is not allowed in Safe C++; the checker cannot follow the borrow inside it; pass the reference, view or iterator itself
2 errors generated.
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
