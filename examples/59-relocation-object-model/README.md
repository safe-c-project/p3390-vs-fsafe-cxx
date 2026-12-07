# 59. 2.4 Relocation object model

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

Initialize, append, move out of, copy and print a string; moved-from s is not used again (std::puts stands in for println).

## Original

```cpp
#feature on safety
#include <std2.h>

int main() safe {
  // Objects start off uninitialized. A use of an uninitialized
  // object is ill-formed.
  std2::string s;

  // Require explicit initialization.
  s = std2::string("Hello ");

  // Require explicit mutation.
  mut s.append("World");

  // Require explicit relocation.
  std2::string s2 = rel s;  // Now s is uninitialized.

  // Require explicit non-trivial copy.
  std2::string s3 = cpy s2;

  // `Hello World`.
  println(s3);
}
```

## -fsafe-cxx version (accepts)

```cpp
// Example 59: initialize, mutate, move out of, then copy a string; print the copy.
#include <cstdio>
#include <string>
#include <utility>

int main() {
  std::string s;
  s = std::string("Hello ");
  s.append("World");
  std::string s2 = std::move(s); // s is moved-from and not used again
  std::string s3 = s2;
  std::puts(s3.c_str());
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,23 +1,13 @@
-#feature on safety
-#include <std2.h>
+// Example 59: initialize, mutate, move out of, then copy a string; print the copy.
+#include <cstdio>
+#include <string>
+#include <utility>
 
-int main() safe {
-  // Objects start off uninitialized. A use of an uninitialized
-  // object is ill-formed.
-  std2::string s;
-
-  // Require explicit initialization.
-  s = std2::string("Hello ");
-
-  // Require explicit mutation.
-  mut s.append("World");
-
-  // Require explicit relocation.
-  std2::string s2 = rel s;  // Now s is uninitialized.
-
-  // Require explicit non-trivial copy.
-  std2::string s3 = cpy s2;
-
-  // `Hello World`.
-  println(s3);
-}
\ No newline at end of file
+int main() {
+  std::string s;
+  s = std::string("Hello ");
+  s.append("World");
+  std::string s2 = std::move(s); // s is moved-from and not used again
+  std::string s3 = s2;
+  std::puts(s3.c_str());
+}
```
