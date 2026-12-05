# compile-fail/box_incomplete. compile-fail

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | rejects | rejects |

**Result:** plain C++ already rejects it.

box of an incomplete type. unique_ptr<incomplete> destroyed is ill-formed plain C++ (sizeof incomplete), so nothing for the checker.

## Original

```cpp
// Copyright 2024 Christian Mazakas
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

#feature on safety

#include <std2.h>

struct incomplete;

std2::box<incomplete> make_incomplete() safe;

void tester() safe
{
  auto p = make_incomplete();
}

int main()
{
}
```

## -fsafe-cxx version (rejects)

```cpp
// Port of compile-fail/box_incomplete: an owning pointer to an incomplete type is destroyed.
#include <memory>
struct incomplete;
std::unique_ptr<incomplete> make_incomplete();
void tester() {
  auto p = make_incomplete();
}
int main() {}
```

Compiler output:

```text
In file included from ours.cpp:2:
In file included from /Library/Developer/CommandLineTools/SDKs/MacOSX.sdk/usr/include/c++/v1/memory:950:
In file included from /Library/Developer/CommandLineTools/SDKs/MacOSX.sdk/usr/include/c++/v1/__memory/inout_ptr.h:16:
In file included from /Library/Developer/CommandLineTools/SDKs/MacOSX.sdk/usr/include/c++/v1/__memory/shared_ptr.h:36:
/Library/Developer/CommandLineTools/SDKs/MacOSX.sdk/usr/include/c++/v1/__memory/unique_ptr.h:73:19: error: invalid application of 'sizeof' to an incomplete type 'incomplete'
   73 |     static_assert(sizeof(_Tp) >= 0, "cannot delete an incomplete type");
      |                   ^~~~~~~~~~~
/Library/Developer/CommandLineTools/SDKs/MacOSX.sdk/usr/include/c++/v1/__memory/unique_ptr.h:291:7: note: in instantiation of member function 'std::default_delete<incomplete>::operator()' requested here
  291 |       __deleter_(__tmp);
      |       ^
/Library/Developer/CommandLineTools/SDKs/MacOSX.sdk/usr/include/c++/v1/__memory/unique_ptr.h:257:71: note: in instantiation of member function 'std::unique_ptr<incomplete>::reset' requested here
  257 |   _LIBCPP_HIDE_FROM_ABI _LIBCPP_CONSTEXPR_SINCE_CXX23 ~unique_ptr() { reset(); }
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,20 +1,8 @@
-// Copyright 2024 Christian Mazakas
-// Distributed under the Boost Software License, Version 1.0. (See accompanying
-// file LICENSE.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
-
-#feature on safety
-
-#include <std2.h>
-
+// Port of compile-fail/box_incomplete: an owning pointer to an incomplete type is destroyed.
+#include <memory>
 struct incomplete;
-
-std2::box<incomplete> make_incomplete() safe;
-
-void tester() safe
-{
+std::unique_ptr<incomplete> make_incomplete();
+void tester() {
   auto p = make_incomplete();
 }
-
-int main()
-{
-}
+int main() {}
```
