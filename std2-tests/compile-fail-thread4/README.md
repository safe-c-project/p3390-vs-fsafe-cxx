# compile-fail/thread4. compile-fail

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

Thread receives a mutable borrow of a local (std::ref(x)).

## Original

```cpp
// Copyright 2024 Christian Mazakas
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

#feature on safety

#include <std2.h>

void foo/(a)(int^/a x) safe
{}

int main() safe
{
  int x = 1337;
  std2::thread t(foo, ^x);
}
```

## -fsafe-cxx version (rejects)

```cpp
// Port of compile-fail/thread4: a thread receives a mutable borrow of a local.
#include <functional>
#include <thread>
void foo(int& x) {}
int main() {
  int x = 1337;
  std::jthread t(foo, std::ref(x));
}
```

Compiler output:

```text
ours.cpp:7:23: error: a thread given something it does not own is not allowed in Safe C++; capture by value only owned data (move it in); share std::shared_ptr<const T>, an atomic or a monitor class
    7 |   std::jthread t(foo, std::ref(x));
      |                       ^
ours.cpp:7:23: error: 'ref' is not allowed in Safe C++; it is not on the Safe C++ library list yet; use a listed alternative, or call it from a file that is not Safe C++
2 errors generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,16 +1,8 @@
-// Copyright 2024 Christian Mazakas
-// Distributed under the Boost Software License, Version 1.0. (See accompanying
-// file LICENSE.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
-
-#feature on safety
-
-#include <std2.h>
-
-void foo/(a)(int^/a x) safe
-{}
-
-int main() safe
-{
+// Port of compile-fail/thread4: a thread receives a mutable borrow of a local.
+#include <functional>
+#include <thread>
+void foo(int& x) {}
+int main() {
   int x = 1337;
-  std2::thread t(foo, ^x);
+  std::jthread t(foo, std::ref(x));
 }
```
