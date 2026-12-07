# compile-fail/panic/optional3. compile-fail/panic

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | traps | rejects |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** we reject at compile time what Circle stops at run time.

unwrap() on empty optional; port uses *mx, refused at compile time (Circle panics at run time).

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
  std2::optional<int> mx = .none;
  mx.unwrap();
}
```

## -fsafe-cxx version (rejects)

```cpp
// Port of compile-fail/panic/optional3: unwrap() on an empty optional (std: operator*).
#include <optional>
int main() {
  std::optional<int> mx = std::nullopt;
  (void)*mx;
}
```

Compiler output:

```text
ours.cpp:5:9: error: dereferencing 'mx', which may be null here is not allowed in Safe C++; check it first (if (p)), or give it a value
    5 |   (void)*mx;
      |         ^
1 error generated.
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
-  std2::optional<int> mx = .none;
-  mx.unwrap();
+// Port of compile-fail/panic/optional3: unwrap() on an empty optional (std: operator*).
+#include <optional>
+int main() {
+  std::optional<int> mx = std::nullopt;
+  (void)*mx;
 }
```
