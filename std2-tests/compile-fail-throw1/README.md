# compile-fail/throw1. compile-fail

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

Throws a string_view of a local string; the handler reads it after unwinding destroyed the string.

## Original

```cpp
#feature on safety
#include <std2.h>

int main() {
  using namespace std2;

  try {
    string s("A stack string");
    string_view sv = s;

    // Error: s constrained to live as long as static, but s does not live
    // that long.
    throw sv;

  } catch(string_view sv) {
    println(sv);
  }
}
```

## -fsafe-cxx version (rejects)

```cpp
// Port of compile-fail/throw1: throw a string_view of a local string; the handler reads it
// after the string was destroyed by unwinding.
#include <iostream>
#include <string>
#include <string_view>
int main() {
  try {
    std::string s("A stack string");
    std::string_view sv = s;
    throw sv;
  } catch (std::string_view sv) {
    std::cout << sv << "\n";
  }
}
```

Compiler output:

```text
ours.cpp:10:5: error: throwing a reference, pointer, view or iterator is not allowed in Safe C++; throw a value that owns its data
   10 |     throw sv;
      |     ^
ours.cpp:12:5: error: a global standard stream is not allowed in Safe C++; every thread shares its formatting state unlocked; use std::println, std::printf or std::puts
   12 |     std::cout << sv << "\n";
      |     ^
2 errors generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,18 +1,14 @@
-#feature on safety
-#include <std2.h>
-
+// Port of compile-fail/throw1: throw a string_view of a local string; the handler reads it
+// after the string was destroyed by unwinding.
+#include <iostream>
+#include <string>
+#include <string_view>
 int main() {
-  using namespace std2;
-
   try {
-    string s("A stack string");
-    string_view sv = s;
-
-    // Error: s constrained to live as long as static, but s does not live
-    // that long.
+    std::string s("A stack string");
+    std::string_view sv = s;
     throw sv;
-
-  } catch(string_view sv) {
-    println(sv);
+  } catch (std::string_view sv) {
+    std::cout << sv << "\n";
   }
-}
\ No newline at end of file
+}
```
