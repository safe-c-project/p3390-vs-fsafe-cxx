# compile-fail/panic/vector1. compile-fail/panic

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | traps | traps |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** same verdict.

Subscript one past the end of a vector (exit 133).

## Original

```cpp
// Copyright 2024 Christian Mazakas
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

#pragma once
#feature on safety

#include <std2.h>

int main()
{
  std2::vector<int> xs = {0, 1, 2, 3};
  xs[xs.size()];
}
```

## -fsafe-cxx version (traps)

```cpp
// Port of compile-fail/panic/vector1: subscript one past the end of a vector.
#include <vector>
int main() {
  std::vector<int> xs = {0, 1, 2, 3};
  xs[xs.size()];
}
```

Compiler output:

```text
ours.cpp:5:3: warning: ignoring return value of function declared with 'nodiscard' attribute [-Wunused-result]
    5 |   xs[xs.size()];
      |   ^~~~~~~~~~~~~
1 warning generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,14 +1,6 @@
-// Copyright 2024 Christian Mazakas
-// Distributed under the Boost Software License, Version 1.0. (See accompanying
-// file LICENSE.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
-
-#pragma once
-#feature on safety
-
-#include <std2.h>
-
-int main()
-{
-  std2::vector<int> xs = {0, 1, 2, 3};
+// Port of compile-fail/panic/vector1: subscript one past the end of a vector.
+#include <vector>
+int main() {
+  std::vector<int> xs = {0, 1, 2, 3};
   xs[xs.size()];
 }
```
