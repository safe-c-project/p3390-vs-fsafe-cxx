# compile-fail/panic/optional2. compile-fail/panic

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | traps | traps |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** same verdict.

ok_or then unwrap of an error. With std::expected on the library list, reading the value of an expected holding an error stops the program (libc++ hardening), as Circle panics.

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

## -fsafe-cxx version (traps)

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
1 warning generated.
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
