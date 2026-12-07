# 36. 2.2.6 Lifetime error reporting

From the Safe C++ proposal, P3390 ([paper](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)).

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

view into s, s assigned, view used; our message says "this" where it should name view.

## Original

```cpp
#feature on safety
#include <std2.h>

int main() safe {
  std2::string s("Hello safety");

  // (B) - borrow occurs here.
  std2::string_view view = s;

  // (A) - invalidating action
  s = std2::string("A different string");

  // (U) - use that extends borrow
  std2::println(view);
}
```

## -fsafe-cxx version (rejects)

```cpp
// Circle 36: view into s, then s is assigned, then the view is used.
#include <cstdio>
#include <string>
#include <string_view>

static void println(std::string_view sv) { std::printf("%s\n", std::string(sv).c_str()); }

int main() {
  std::string s("Hello safety");
  std::string_view view = s;
  s = std::string("A different string");
  println(view);
}
```

Compiler output:

```text
ours.cpp:10:27: error: 'view' points into 's', which a later call may move or free before 'view' is used
   10 |   std::string_view view = s;
      |                           ^
ours.cpp:11:5: note: this call may move or free what 's' holds
   11 |   s = std::string("A different string");
      |   ~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ours.cpp:12:11: note: 'view' is used here; keep an index instead of a reference, iterator or view, or take it again after the call
   12 |   println(view);
      |           ^~~~
note: 16 function bodies with errors were not checked for nullable pointers, locks or lifetimes, and may have more errors
1 error generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,15 +1,13 @@
-#feature on safety
-#include <std2.h>
+// Circle 36: view into s, then s is assigned, then the view is used.
+#include <cstdio>
+#include <string>
+#include <string_view>
 
-int main() safe {
-  std2::string s("Hello safety");
+static void println(std::string_view sv) { std::printf("%s\n", std::string(sv).c_str()); }
 
-  // (B) - borrow occurs here.
-  std2::string_view view = s;
-
-  // (A) - invalidating action
-  s = std2::string("A different string");
-
-  // (U) - use that extends borrow
-  std2::println(view);
-}
\ No newline at end of file
+int main() {
+  std::string s("Hello safety");
+  std::string_view view = s;
+  s = std::string("A different string");
+  println(view);
+}
```
