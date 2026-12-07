# compile-fail/vector1. compile-fail

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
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

vector<string_view> keeps a view of an array that went out of scope. We refuse vector<string_view> outright rather than tracking the expired loan.

## Original

```cpp
#feature on safety

#include <std2.h>

int main() safe {
  std2::vector<std2::string_view> strs = {};
  {
    const char buf[] = {'h', 'e', 'l', 'l', 'o' };
    std2::string_view sv = buf;
    strs^.push_back(sv);
  }

  strs.size();
}
```

## -fsafe-cxx version (rejects)

```cpp
// Port of compile-fail/vector1: a vector of string_view keeps a view of an array that went out
// of scope, then the vector is used.
#include <array>
#include <string_view>
#include <vector>
int main() {
  std::vector<std::string_view> strs = {};
  {
    const std::array<char, 5> buf = {'h', 'e', 'l', 'l', 'o'};
    std::string_view sv(buf.begin(), buf.end());
    strs.push_back(sv);
  }
  strs.size();
}
```

Compiler output:

```text
ours.cpp:13:3: warning: ignoring return value of function declared with 'nodiscard' attribute [-Wunused-result]
   13 |   strs.size();
      |   ^~~~~~~~~~~
ours.cpp:10:22: error: building a view from iterators or an initializer_list is not allowed in Safe C++; view a container, then take subspan() or substr()
   10 |     std::string_view sv(buf.begin(), buf.end());
      |                      ^
1 warning and 1 error generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,14 +1,14 @@
-#feature on safety
-
-#include <std2.h>
-
-int main() safe {
-  std2::vector<std2::string_view> strs = {};
+// Port of compile-fail/vector1: a vector of string_view keeps a view of an array that went out
+// of scope, then the vector is used.
+#include <array>
+#include <string_view>
+#include <vector>
+int main() {
+  std::vector<std::string_view> strs = {};
   {
-    const char buf[] = {'h', 'e', 'l', 'l', 'o' };
-    std2::string_view sv = buf;
-    strs^.push_back(sv);
+    const std::array<char, 5> buf = {'h', 'e', 'l', 'l', 'o'};
+    std::string_view sv(buf.begin(), buf.end());
+    strs.push_back(sv);
   }
-
   strs.size();
 }
```
