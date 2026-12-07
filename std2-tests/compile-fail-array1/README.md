# compile-fail/array1. compile-fail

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

Write to i while a borrow of i read out of a vector is live. We refuse any vector of borrows (blanket rule), so the specific write-while-borrowed check is never reached.

## Original

```cpp
// A test for https://github.com/cppalliance/safe-cpp/issues/72
#feature on safety
#include <std2.h>
using namespace std2;

int main() safe {
  int i = 0;
  int j = 1;
  vector<const int^> v { ^const i, ^const j }; 

  const int^ bi = v[0];

  // Mutation of i while the loan in v is live should make this
  // ill-formed.
  i = 1;

  // Keep the loan in scope.
  int x = *bi;
}
```

## -fsafe-cxx version (rejects)

```cpp
// Port of compile-fail/array1: a vector holds shared borrows of i and j; i is written while
// a borrow taken out of the vector is still used.
#include <functional>
#include <vector>
int main() {
  int i = 0;
  int j = 1;
  std::vector<std::reference_wrapper<const int>> v{std::cref(i), std::cref(j)};
  const int& bi = v[0];
  i = 1;
  int x = bi;
  (void)x;
}
```

Compiler output:

```text
ours.cpp:8:50: error: std::reference_wrapper is not allowed in Safe C++; it is not on the Safe C++ library list yet
    8 |   std::vector<std::reference_wrapper<const int>> v{std::cref(i), std::cref(j)};
      |                                                  ^
ours.cpp:8:51: error: an initializer list of references, views or iterators is not allowed in Safe C++; pass them one by one, or put owned values in the list
    8 |   std::vector<std::reference_wrapper<const int>> v{std::cref(i), std::cref(j)};
      |                                                   ^
ours.cpp:8:52: error: 'cref' is not allowed in Safe C++; it is not on the Safe C++ library list yet; use a listed alternative, or call it from a file that is not Safe C++
    8 |   std::vector<std::reference_wrapper<const int>> v{std::cref(i), std::cref(j)};
      |                                                    ^
ours.cpp:8:66: error: 'cref' is not allowed in Safe C++; it is not on the Safe C++ library list yet; use a listed alternative, or call it from a file that is not Safe C++
    8 |   std::vector<std::reference_wrapper<const int>> v{std::cref(i), std::cref(j)};
      |                                                                  ^
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,19 +1,13 @@
-// A test for https://github.com/cppalliance/safe-cpp/issues/72
-#feature on safety
-#include <std2.h>
-using namespace std2;
-
-int main() safe {
+// Port of compile-fail/array1: a vector holds shared borrows of i and j; i is written while
+// a borrow taken out of the vector is still used.
+#include <functional>
+#include <vector>
+int main() {
   int i = 0;
   int j = 1;
-  vector<const int^> v { ^const i, ^const j }; 
-
-  const int^ bi = v[0];
-
-  // Mutation of i while the loan in v is live should make this
-  // ill-formed.
+  std::vector<std::reference_wrapper<const int>> v{std::cref(i), std::cref(j)};
+  const int& bi = v[0];
   i = 1;
-
-  // Keep the loan in scope.
-  int x = *bi;
-}
\ No newline at end of file
+  int x = bi;
+  (void)x;
+}
```
