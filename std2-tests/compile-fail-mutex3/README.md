# compile-fail/mutex3. compile-fail

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | rejects | rejects |

**Result:** plain C++ already rejects it.

Relocating a mutex. std::move of std::mutex is ill-formed plain C++ (deleted ctor). The test is also commented out in Circle's CMakeLists.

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
  std2::mutex<int> mtx2 = rel mtx;
}
```

## -fsafe-cxx version (rejects)

```cpp
// Port of compile-fail/mutex3: move (relocate) a mutex.
#include <mutex>
int main() {
  std::mutex mtx;
  std::mutex mtx2 = std::move(mtx);
}
```

Compiler output:

```text
ours.cpp:5:14: error: call to deleted constructor of 'std::mutex'
    5 |   std::mutex mtx2 = std::move(mtx);
      |              ^      ~~~~~~~~~~~~~~
/Library/Developer/CommandLineTools/SDKs/MacOSX.sdk/usr/include/c++/v1/__mutex/mutex.h:30:3: note: 'mutex' has been explicitly marked deleted here
   30 |   mutex(const mutex&)            = delete;
      |   ^
note: 3 function bodies with errors were not checked for nullable pointers, locks or lifetimes, and may have more errors
1 error generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,13 +1,6 @@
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
-  std2::mutex<int> mtx2 = rel mtx;
+// Port of compile-fail/mutex3: move (relocate) a mutex.
+#include <mutex>
+int main() {
+  std::mutex mtx;
+  std::mutex mtx2 = std::move(mtx);
 }
```
