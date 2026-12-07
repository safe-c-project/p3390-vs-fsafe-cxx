# 22. 2.2.1 Use-after-free

From the Safe C++ proposal, P3390 ([paper](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)).

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | rejects |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | warns |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | warns |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** we reject a bug Circle compiles unchecked (legacy code).

legacy C++ that Circle compiles unchecked by design (prints garbage); we reject the real dangling view; Circle safe form is 23.

## Original

```cpp
#include <iostream>
#include <string>
#include <string_view>

int main() {
  std::string s = "Hellooooooooooooooo ";
  std::string_view sv = s + "World\n";
  std::cout << sv;
}
```

## -fsafe-cxx version (rejects)

```cpp
// Circle 22 (legacy C++, compiled without safety): string_view bound to a temporary string.
#include <iostream>
#include <string>
#include <string_view>

int main() {
  std::string s = "Hellooooooooooooooo ";
  std::string_view sv = s + "World\n";
  std::cout << sv;
}
```

Compiler output:

```text
ours.cpp:8:25: warning: temporary whose address is used as value of local variable 'sv' will be destroyed at the end of the full-expression [-Wdangling]
    8 |   std::string_view sv = s + "World\n";
      |                         ^~~~~~~~~~~~~
ours.cpp:8:25: error: temporary object does not live long enough [-Werror,-Wlifetime-safety-use-after-scope]
    8 |   std::string_view sv = s + "World\n";
      |                         ^~~~~~~~~~~~~
ours.cpp:8:29: note: temporary object is destroyed here
    8 |   std::string_view sv = s + "World\n";
      |                             ^
ours.cpp:9:16: note: later used here
    9 |   std::cout << sv;
      |                ^~
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,3 +1,4 @@
+// Circle 22 (legacy C++, compiled without safety): string_view bound to a temporary string.
 #include <iostream>
 #include <string>
 #include <string_view>
@@ -6,4 +7,4 @@
   std::string s = "Hellooooooooooooooo ";
   std::string_view sv = s + "World\n";
   std::cout << sv;
-}
\ No newline at end of file
+}
```
