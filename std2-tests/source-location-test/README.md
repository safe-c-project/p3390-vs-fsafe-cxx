# source_location_test. run

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | rejects |

**Result:** we reject safe code.

Prints source_location::current().file_name(). False positive: library gap.

## Original

```cpp
// Copyright 2024 Christian Mazakas
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

#feature on safety

#include <std2.h>
#include <cstdio>

template<class T, class U>
void assert_eq(const T^ t, const U^ u) safe
{
  if (*t != *u) throw "unequal values";
}

void assert_true(bool b) safe
{
  if (!b) throw "failed boolean assertion";
}

void source_location() safe
{
  char buf[] = {'l','m','a','o'};
  auto loc = std2::source_location::current(buf);
  unsafe { printf("%s\n", loc.file_name()); }
}

int main() {
  source_location();
}
```

## -fsafe-cxx version (rejects)

```cpp
// Port of source_location_test: print the current file name. Circle calls printf in an unsafe
// block; puts prints the same text without C varargs.
#include <cstdio>
#include <source_location>
void source_location() {
  auto loc = std::source_location::current();
  std::puts(loc.file_name());
}
int main() { source_location(); }
```

Compiler output:

```text
ours.cpp:6:8: error: std::source_location is not allowed in Safe C++; it is not on the Safe C++ library list yet
    6 |   auto loc = std::source_location::current();
      |        ^
ours.cpp:6:14: error: 'current' is not allowed in Safe C++; it is not on the Safe C++ library list yet; use a listed alternative, or call it from a file that is not Safe C++
    6 |   auto loc = std::source_location::current();
      |              ^
ours.cpp:7:13: error: raw pointer passed to unchecked library function 'puts'; only a string literal or a std::string's c_str() can be passed
    7 |   std::puts(loc.file_name());
      |             ^
ours.cpp:7:13: error: 'file_name' is not allowed in Safe C++; it is not on the Safe C++ library list yet; use a listed alternative, or call it from a file that is not Safe C++
4 errors generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,30 +1,9 @@
-// Copyright 2024 Christian Mazakas
-// Distributed under the Boost Software License, Version 1.0. (See accompanying
-// file LICENSE.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
-
-#feature on safety
-
-#include <std2.h>
+// Port of source_location_test: print the current file name. Circle calls printf in an unsafe
+// block; puts prints the same text without C varargs.
 #include <cstdio>
-
-template<class T, class U>
-void assert_eq(const T^ t, const U^ u) safe
-{
-  if (*t != *u) throw "unequal values";
+#include <source_location>
+void source_location() {
+  auto loc = std::source_location::current();
+  std::puts(loc.file_name());
 }
-
-void assert_true(bool b) safe
-{
-  if (!b) throw "failed boolean assertion";
-}
-
-void source_location() safe
-{
-  char buf[] = {'l','m','a','o'};
-  auto loc = std2::source_location::current(buf);
-  unsafe { printf("%s\n", loc.file_name()); }
-}
-
-int main() {
-  source_location();
-}
+int main() { source_location(); }
```
