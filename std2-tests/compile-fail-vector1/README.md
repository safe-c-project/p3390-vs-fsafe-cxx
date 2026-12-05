# compile-fail/vector1. compile-fail

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | rejects | rejects |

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
ours.cpp:7:33: error: a variable whose type holds a borrow inside a class is not allowed in Safe C++; keep the reference, view or iterator in a variable of its own
    7 |   std::vector<std::string_view> strs = {};
      |                                 ^
ours.cpp:7:40: error: a temporary of a class that holds a borrow is not allowed in Safe C++; the checker cannot follow the borrow inside it; pass the reference, view or iterator itself
    7 |   std::vector<std::string_view> strs = {};
      |                                        ^
ours.cpp:10:22: error: building a view from iterators or an initializer_list is not allowed in Safe C++; view a container, then take subspan() or substr()
   10 |     std::string_view sv(buf.begin(), buf.end());
      |                      ^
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
