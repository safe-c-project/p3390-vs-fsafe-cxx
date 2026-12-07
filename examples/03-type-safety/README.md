# 03. 1.5.2 Type safety

From the Safe C++ proposal, P3390 ([paper](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)).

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

box -> unique_ptr<std::string> (string_view element would hit the unrelated borrow-in-class ban); both Circle errors reported: use after move and deref of a maybe-null p.

## Original

```cpp
#feature on safety
#include <std2.h>

int main() safe {
  // p is uninitialized.
  std2::box<std2::string_view> p;

  // Error: p is uninitialized.
  println(*p);

  // p is definitely initialized.
  p = std2::box<std2::string_view>("Hello Safety");

  // Ok.
  println(*p);

  // p is moved into q. Now p is uninitialized again.
  auto q = rel p;

  // Error: p is uninitialized.
  println(*p);
}
```

## Variant ours-null.cpp (rejects)

```cpp
// Circle 03, first error only: dereference of an empty unique_ptr (Circle: compile-time error).
#include <cstdio>
#include <memory>
#include <string>

int main() {
  std::unique_ptr<std::string> p;
  std::printf("%s\n", p->c_str());
}
```

Compiler output:

```text
ours-null.cpp:8:23: error: dereferencing 'p', which may be null here is not allowed in Safe C++; check it first (if (p)), or give it a value
    8 |   std::printf("%s\n", p->c_str());
      |                       ^
1 error generated.
```

## -fsafe-cxx version (rejects)

```cpp
// Circle 03: use of an empty box, then use after the box is moved out.
// std::unique_ptr is the analog of std2::box; its empty state is the C++ version of "uninitialized".
// Element is std::string, not string_view: our rules refuse a borrow inside unique_ptr, which is not
// what this example tests.
#include <cstdio>
#include <memory>
#include <string>

int main() {
  std::unique_ptr<std::string> p;
  std::printf("%s\n", p->c_str());  // Circle error 1: p is uninitialized (here: null deref)
  p = std::make_unique<std::string>(std::string("Hello Safety"));
  std::printf("%s\n", p->c_str());
  auto q = std::move(p);
  std::printf("%s\n", p->c_str());  // Circle error 2: p is uninitialized (here: use after move)
}
```

Compiler output:

```text
ours.cpp:15:23: error: 'p' is used after it was moved from; assign it a new value first
   15 |   std::printf("%s\n", p->c_str());  // Circle error 2: p is uninitialized (here: use after move)
      |                       ^
ours.cpp:14:12: note: moved from here
   14 |   auto q = std::move(p);
      |            ^
ours.cpp:11:23: error: dereferencing 'p', which may be null here is not allowed in Safe C++; check it first (if (p)), or give it a value
   11 |   std::printf("%s\n", p->c_str());  // Circle error 1: p is uninitialized (here: null deref)
      |                       ^
2 errors generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,22 +1,16 @@
-#feature on safety
-#include <std2.h>
+// Circle 03: use of an empty box, then use after the box is moved out.
+// std::unique_ptr is the analog of std2::box; its empty state is the C++ version of "uninitialized".
+// Element is std::string, not string_view: our rules refuse a borrow inside unique_ptr, which is not
+// what this example tests.
+#include <cstdio>
+#include <memory>
+#include <string>
 
-int main() safe {
-  // p is uninitialized.
-  std2::box<std2::string_view> p;
-
-  // Error: p is uninitialized.
-  println(*p);
-
-  // p is definitely initialized.
-  p = std2::box<std2::string_view>("Hello Safety");
-
-  // Ok.
-  println(*p);
-
-  // p is moved into q. Now p is uninitialized again.
-  auto q = rel p;
-
-  // Error: p is uninitialized.
-  println(*p);
-}
\ No newline at end of file
+int main() {
+  std::unique_ptr<std::string> p;
+  std::printf("%s\n", p->c_str());  // Circle error 1: p is uninitialized (here: null deref)
+  p = std::make_unique<std::string>(std::string("Hello Safety"));
+  std::printf("%s\n", p->c_str());
+  auto q = std::move(p);
+  std::printf("%s\n", p->c_str());  // Circle error 2: p is uninitialized (here: use after move)
+}
```
