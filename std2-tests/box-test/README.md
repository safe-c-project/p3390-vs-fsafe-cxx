# box_test. run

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

unique_ptr and nested unique_ptr, mutable borrow of the pointee; runs, exit 0. Niche sizeof check dropped (no analog).

## Original

```cpp
// Copyright 2024 Christian Mazakas
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

#feature on safety

#include <std2.h>
#include "helpers.h"

void box_constructor() safe
{
  {
    std2::box<int> p(1337);

    assert_eq(mut *p, 1337);
    assert_eq(*p, 1337);

    // Bind a mutable borrow.
    int^ x = mut *p;
    *x = 7331;

    assert_eq(*p, 7331);
  }

  {
    std2::box<std2::box<int>> p(std2::box<int>(1337));
    assert_eq(**p, 1337);
  }
}

// proves niche optimization
static_assert(sizeof(std2::unique_ptr<int>) == sizeof(std2::box<int>));

void unique_ptr_constructor() safe
{
  std2::unique_ptr<int> p = .some(std2::box<int>(1337));
  auto x = match(p) -> int {
    .some(x) => *x;
    .none => 7331;
  };

  assert_eq(x, 1337);

}

int main()
{
  box_constructor();
  unique_ptr_constructor();
}
```

## -fsafe-cxx version (accepts)

```cpp
// Port of box_test: box -> std::unique_ptr; std2::unique_ptr (optional<box>) -> a nullable
// std::unique_ptr. The sizeof niche check has no std analog and is dropped.
#include <memory>
#include <stdexcept>
template <class T, class U>
void assert_eq(const T& t, const U& u) { if (!(t == u)) throw std::runtime_error("unequal values"); }
void box_constructor() {
  {
    std::unique_ptr<int> p = std::make_unique<int>(1337);
    assert_eq(*p, 1337);
    int& x = *p;
    x = 7331;
    assert_eq(*p, 7331);
  }
  {
    std::unique_ptr<std::unique_ptr<int>> p =
        std::make_unique<std::unique_ptr<int>>(std::make_unique<int>(1337));
    assert_eq(**p, 1337);
  }
}
void unique_ptr_constructor() {
  std::unique_ptr<int> p = std::make_unique<int>(1337);
  int x = p ? *p : 7331;
  assert_eq(x, 1337);
}
int main() {
  box_constructor();
  unique_ptr_constructor();
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,50 +1,29 @@
-// Copyright 2024 Christian Mazakas
-// Distributed under the Boost Software License, Version 1.0. (See accompanying
-// file LICENSE.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
-
-#feature on safety
-
-#include <std2.h>
-#include "helpers.h"
-
-void box_constructor() safe
-{
+// Port of box_test: box -> std::unique_ptr; std2::unique_ptr (optional<box>) -> a nullable
+// std::unique_ptr. The sizeof niche check has no std analog and is dropped.
+#include <memory>
+#include <stdexcept>
+template <class T, class U>
+void assert_eq(const T& t, const U& u) { if (!(t == u)) throw std::runtime_error("unequal values"); }
+void box_constructor() {
   {
-    std2::box<int> p(1337);
-
-    assert_eq(mut *p, 1337);
+    std::unique_ptr<int> p = std::make_unique<int>(1337);
     assert_eq(*p, 1337);
-
-    // Bind a mutable borrow.
-    int^ x = mut *p;
-    *x = 7331;
-
+    int& x = *p;
+    x = 7331;
     assert_eq(*p, 7331);
   }
-
   {
-    std2::box<std2::box<int>> p(std2::box<int>(1337));
+    std::unique_ptr<std::unique_ptr<int>> p =
+        std::make_unique<std::unique_ptr<int>>(std::make_unique<int>(1337));
     assert_eq(**p, 1337);
   }
 }
-
-// proves niche optimization
-static_assert(sizeof(std2::unique_ptr<int>) == sizeof(std2::box<int>));
-
-void unique_ptr_constructor() safe
-{
-  std2::unique_ptr<int> p = .some(std2::box<int>(1337));
-  auto x = match(p) -> int {
-    .some(x) => *x;
-    .none => 7331;
-  };
-
+void unique_ptr_constructor() {
+  std::unique_ptr<int> p = std::make_unique<int>(1337);
+  int x = p ? *p : 7331;
   assert_eq(x, 1337);
-
 }
-
-int main()
-{
+int main() {
   box_constructor();
   unique_ptr_constructor();
 }
```
