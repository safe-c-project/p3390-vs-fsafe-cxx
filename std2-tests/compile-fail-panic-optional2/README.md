# compile-fail/panic/optional2. compile-fail/panic

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | traps | rejects |

**Result:** we reject at compile time what Circle stops at run time.

ok_or then unwrap of an error. We reject only because std::expected is not on our library list, so the check on value() is never exercised (library gap, not a hole).

## Original

```cpp
// Copyright 2024 Christian Mazakas
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

#pragma once
#feature on safety

#include <std2.h>

class error_code
{
  public:

  error_code() safe = default;
};

int main()
{
  std2::optional<int> mx = .none;
  std2::expected<int, error_code> mx2 = mx.ok_or(error_code{});
  mx2.unwrap();
}
```

## -fsafe-cxx version (rejects)

```cpp
// Port of compile-fail/panic/optional2: ok_or on an empty optional, then unwrap the expected
// (std: build the expected by hand, then value()).
#include <expected>
#include <optional>
class error_code {
public:
  error_code() = default;
};
int main() {
  std::optional<int> mx = std::nullopt;
  std::expected<int, error_code> mx2 =
      mx ? std::expected<int, error_code>(*mx) : std::unexpected(error_code{});
  mx2.value();
}
```

Compiler output:

```text
ours.cpp:13:3: warning: ignoring return value of function declared with 'nodiscard' attribute [-Wunused-result]
   13 |   mx2.value();
      |   ^~~~~~~~~~~
ours.cpp:11:34: error: std::expected is not allowed in Safe C++; it is not on the Safe C++ library list yet
   11 |   std::expected<int, error_code> mx2 =
      |                                  ^
ours.cpp:12:12: error: 'expected' is not allowed in Safe C++; it is not on the Safe C++ library list yet; use a listed alternative, or call it from a file that is not Safe C++
   12 |       mx ? std::expected<int, error_code>(*mx) : std::unexpected(error_code{});
      |            ^
ours.cpp:12:50: error: 'expected' is not allowed in Safe C++; it is not on the Safe C++ library list yet; use a listed alternative, or call it from a file that is not Safe C++
   12 |       mx ? std::expected<int, error_code>(*mx) : std::unexpected(error_code{});
      |                                                  ^
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,22 +1,14 @@
-// Copyright 2024 Christian Mazakas
-// Distributed under the Boost Software License, Version 1.0. (See accompanying
-// file LICENSE.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
-
-#pragma once
-#feature on safety
-
-#include <std2.h>
-
-class error_code
-{
-  public:
-
-  error_code() safe = default;
+// Port of compile-fail/panic/optional2: ok_or on an empty optional, then unwrap the expected
+// (std: build the expected by hand, then value()).
+#include <expected>
+#include <optional>
+class error_code {
+public:
+  error_code() = default;
 };
-
-int main()
-{
-  std2::optional<int> mx = .none;
-  std2::expected<int, error_code> mx2 = mx.ok_or(error_code{});
-  mx2.unwrap();
+int main() {
+  std::optional<int> mx = std::nullopt;
+  std::expected<int, error_code> mx2 =
+      mx ? std::expected<int, error_code>(*mx) : std::unexpected(error_code{});
+  mx2.value();
 }
```
