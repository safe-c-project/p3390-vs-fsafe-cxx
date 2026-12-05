# compile-fail/box1. compile-fail

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | rejects | rejects |

**Result:** plain C++ already rejects it.

Assigns an int to the inner box; explicit-ctor test. The unique_ptr analog is ill-formed plain C++.

## Original

```cpp
// Copyright 2024 Christian Mazakas
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

#feature on safety

#include <std2.h>

struct incomplete;

int main()
{
  std2::box<std2::box<int>> p{std2::box<int>{1337}};
  mut *p = 7331;
}
```

## -fsafe-cxx version (rejects)

```cpp
// Port of compile-fail/box1: assign an int to the inner box (Circle: box ctor from T is explicit).
#include <memory>
int main() {
  std::unique_ptr<std::unique_ptr<int>> p =
      std::make_unique<std::unique_ptr<int>>(std::make_unique<int>(1337));
  *p = 7331;
}
```

Compiler output:

```text
ours.cpp:6:6: error: no viable overloaded '='
    6 |   *p = 7331;
      |   ~~ ^ ~~~~
/Library/Developer/CommandLineTools/SDKs/MacOSX.sdk/usr/include/c++/v1/__memory/unique_ptr.h:227:67: note: candidate function not viable: no known conversion from 'int' to 'unique_ptr<int>' for 1st argument
  227 |   _LIBCPP_HIDE_FROM_ABI _LIBCPP_CONSTEXPR_SINCE_CXX23 unique_ptr& operator=(unique_ptr&& __u) _NOEXCEPT {
      |                                                                   ^         ~~~~~~~~~~~~~~~~
/Library/Developer/CommandLineTools/SDKs/MacOSX.sdk/usr/include/c++/v1/__memory/unique_ptr.h:259:67: note: candidate function not viable: no known conversion from 'int' to 'nullptr_t' (aka 'std::nullptr_t') for 1st argument
  259 |   _LIBCPP_HIDE_FROM_ABI _LIBCPP_CONSTEXPR_SINCE_CXX23 unique_ptr& operator=(nullptr_t) _NOEXCEPT {
      |                                                                   ^         ~~~~~~~~~
/Library/Developer/CommandLineTools/SDKs/MacOSX.sdk/usr/include/c++/v1/__memory/unique_ptr.h:128:38: note: candidate function (the implicit copy assignment operator) not viable: no known conversion from 'int' to 'const unique_ptr<int>' for 1st argument
  128 | class _LIBCPP_UNIQUE_PTR_TRIVIAL_ABI unique_ptr {
      |                                      ^~~~~~~~~~
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,15 +1,7 @@
-// Copyright 2024 Christian Mazakas
-// Distributed under the Boost Software License, Version 1.0. (See accompanying
-// file LICENSE.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
-
-#feature on safety
-
-#include <std2.h>
-
-struct incomplete;
-
-int main()
-{
-  std2::box<std2::box<int>> p{std2::box<int>{1337}};
-  mut *p = 7331;
+// Port of compile-fail/box1: assign an int to the inner box (Circle: box ctor from T is explicit).
+#include <memory>
+int main() {
+  std::unique_ptr<std::unique_ptr<int>> p =
+      std::make_unique<std::unique_ptr<int>>(std::make_unique<int>(1337));
+  *p = 7331;
 }
```
