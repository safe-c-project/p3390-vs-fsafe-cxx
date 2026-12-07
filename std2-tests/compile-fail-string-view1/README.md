# compile-fail/string_view1. compile-fail

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | rejects | rejects |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | warns |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** same verdict.

string_view outlives the array it views, then size() is called.

## Original

```cpp
#feature on safety

#include <std2.h>

int main()
{
  std2::string_view sv;
  {
    [char; 4] buf = {};
    sv = buf;
  }
  (void) sv.size();
}
```

## -fsafe-cxx version (rejects)

```cpp
// Port of compile-fail/string_view1: a string_view outlives the array it views.
#include <array>
#include <string_view>
int main() {
  std::string_view sv;
  {
    std::array<char, 4> buf = {};
    sv = std::string_view(buf);
  }
  (void)sv.size();
}
```

Compiler output:

```text
ours.cpp:8:27: error: local variable 'buf' does not live long enough [-Werror,-Wlifetime-safety-use-after-scope]
    8 |     sv = std::string_view(buf);
      |                           ^~~
ours.cpp:9:3: note: local variable 'buf' is destroyed here
    9 |   }
      |   ^
ours.cpp:10:9: note: later used here
   10 |   (void)sv.size();
      |         ^~
1 error generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,13 +1,11 @@
-#feature on safety
-
-#include <std2.h>
-
-int main()
-{
-  std2::string_view sv;
+// Port of compile-fail/string_view1: a string_view outlives the array it views.
+#include <array>
+#include <string_view>
+int main() {
+  std::string_view sv;
   {
-    [char; 4] buf = {};
-    sv = buf;
+    std::array<char, 4> buf = {};
+    sv = std::string_view(buf);
   }
-  (void) sv.size();
+  (void)sv.size();
 }
```
