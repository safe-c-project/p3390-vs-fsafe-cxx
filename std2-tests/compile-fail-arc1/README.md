# compile-fail/arc1. compile-fail

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | rejects | rejects |

**Result:** plain C++ already rejects it.

Assigns an int to arc; checks arc's ctor from T is explicit. The std analog (shared_ptr = int) is ill-formed plain C++ ("no viable overloaded '='"), so nothing for the checker.

## Original

```cpp
// Copyright 2024 Christian Mazakas
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

#feature on safety

#include <std2.h>

int main()
{
  std2::arc<int> p{1337};
  p = 7331;
}
```

## -fsafe-cxx version (rejects)

```cpp
// Port of compile-fail/arc1: assign an int to a shared pointer (Circle: arc ctor from T is explicit).
#include <memory>
int main() {
  std::shared_ptr<int> p = std::make_shared<int>(1337);
  p = 7331;
}
```

Compiler output:

```text
ours.cpp:5:5: error: no viable overloaded '='
    5 |   p = 7331;
      |   ~ ^ ~~~~
/Library/Developer/CommandLineTools/SDKs/MacOSX.sdk/usr/include/c++/v1/__memory/shared_ptr.h:506:42: note: candidate function not viable: no known conversion from 'int' to 'const shared_ptr<int>' for 1st argument
  506 |   _LIBCPP_HIDE_FROM_ABI shared_ptr<_Tp>& operator=(const shared_ptr& __r) _NOEXCEPT {
      |                                          ^         ~~~~~~~~~~~~~~~~~~~~~
/Library/Developer/CommandLineTools/SDKs/MacOSX.sdk/usr/include/c++/v1/__memory/shared_ptr.h:517:42: note: candidate function not viable: no known conversion from 'int' to 'shared_ptr<int>' for 1st argument
  517 |   _LIBCPP_HIDE_FROM_ABI shared_ptr<_Tp>& operator=(shared_ptr&& __r) _NOEXCEPT {
      |                                          ^         ~~~~~~~~~~~~~~~~
/Library/Developer/CommandLineTools/SDKs/MacOSX.sdk/usr/include/c++/v1/__memory/shared_ptr.h:512:42: note: candidate template ignored: could not match 'shared_ptr<_Yp>' against 'int'
  512 |   _LIBCPP_HIDE_FROM_ABI shared_ptr<_Tp>& operator=(const shared_ptr<_Yp>& __r) _NOEXCEPT {
      |                                          ^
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
-int main()
-{
-  std2::arc<int> p{1337};
+// Port of compile-fail/arc1: assign an int to a shared pointer (Circle: arc ctor from T is explicit).
+#include <memory>
+int main() {
+  std::shared_ptr<int> p = std::make_shared<int>(1337);
   p = 7331;
 }
```
