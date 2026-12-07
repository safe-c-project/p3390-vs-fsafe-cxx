# compile-fail/mutex1. compile-fail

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

Borrow of the guarded int escapes the lock and is written later; port is a monitor class returning int&. Circle's CMake regex expects an explicit-ctor error on mutex<int> = 14, not the escape.

## Original

```cpp
// Copyright 2024 Christian Mazakas
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

#feature on safety

#include <std2.h>

int main() safe
{
  std2::mutex<int> mtx = 14;
  int^ x;
  {
    auto guard = mtx.lock();
    x = mut *guard;
  }
  *x = 7331;
}
```

## -fsafe-cxx version (rejects)

```cpp
// Port of compile-fail/mutex1: a mutable borrow of the guarded int escapes the lock and is
// written after the lock is released. std::mutex guards no data, so the guarded int lives in a
// monitor class whose locked method hands out the reference.
#include <mutex>
class Mutex {
  std::mutex m_;
  int value_{};
public:
  explicit Mutex(int v) : value_(v) {}
  int& lock_and_borrow() {
    std::scoped_lock guard(m_);
    return value_;
  }
};
int main() {
  Mutex mtx(14);
  int& x = mtx.lock_and_borrow();
  x = 7331;
}
```

Compiler output:

```text
ours.cpp:10:8: error: a monitor method that returns a borrow or a shared object is not allowed in Safe C++; the borrow would outlive the lock; return an owned copy
   10 |   int& lock_and_borrow() {
      |        ^
1 error generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,18 +1,19 @@
-// Copyright 2024 Christian Mazakas
-// Distributed under the Boost Software License, Version 1.0. (See accompanying
-// file LICENSE.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
-
-#feature on safety
-
-#include <std2.h>
-
-int main() safe
-{
-  std2::mutex<int> mtx = 14;
-  int^ x;
-  {
-    auto guard = mtx.lock();
-    x = mut *guard;
+// Port of compile-fail/mutex1: a mutable borrow of the guarded int escapes the lock and is
+// written after the lock is released. std::mutex guards no data, so the guarded int lives in a
+// monitor class whose locked method hands out the reference.
+#include <mutex>
+class Mutex {
+  std::mutex m_;
+  int value_{};
+public:
+  explicit Mutex(int v) : value_(v) {}
+  int& lock_and_borrow() {
+    std::scoped_lock guard(m_);
+    return value_;
   }
-  *x = 7331;
+};
+int main() {
+  Mutex mtx(14);
+  int& x = mtx.lock_and_borrow();
+  x = 7331;
 }
```
