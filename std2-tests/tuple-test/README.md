# tuple_test. run

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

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

Empty element takes no space in std::tuple; runs, exit 0.

## Original

```cpp
// Copyright 2024 Christian Mazakas
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

#feature on safety

#include <std2.h>

struct empty {};

static_assert(sizeof(std2::tuple<int, empty>) == sizeof(std2::tuple<int>));

int main(){}
```

## -fsafe-cxx version (accepts)

```cpp
// Port of tuple_test: an empty element takes no space in a tuple.
#include <tuple>
struct empty {};
static_assert(sizeof(std::tuple<int, empty>) == sizeof(std::tuple<int>));
int main() {}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,13 +1,5 @@
-// Copyright 2024 Christian Mazakas
-// Distributed under the Boost Software License, Version 1.0. (See accompanying
-// file LICENSE.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
-
-#feature on safety
-
-#include <std2.h>
-
+// Port of tuple_test: an empty element takes no space in a tuple.
+#include <tuple>
 struct empty {};
-
-static_assert(sizeof(std2::tuple<int, empty>) == sizeof(std2::tuple<int>));
-
-int main(){}
+static_assert(sizeof(std::tuple<int, empty>) == sizeof(std::tuple<int>));
+int main() {}
```
