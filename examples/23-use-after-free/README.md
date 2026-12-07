# 23. 2.2.1 Use-after-free

From the Safe C++ proposal, P3390 ([paper](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)).

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | rejects | rejects |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | warns |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | warns |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** same verdict.

string_view of the temporary s + "World" used after the temporary dies.

## Original

```cpp
#feature on safety
#include <std2.h>

int main() safe {
  std2::string s("Hellooooooooooooooo ");
  std2::string_view sv = s + "World\n";
  println(sv);
}
```

## -fsafe-cxx version (rejects)

```cpp
// Circle 23: string_view bound to the temporary from s + "World\n", used after the temporary dies.
#include <cstdio>
#include <string>
#include <string_view>

static void println(std::string_view sv) { std::printf("%s\n", std::string(sv).c_str()); }

int main() {
  std::string s("Hellooooooooooooooo ");
  std::string_view sv = s + "World\n";
  println(sv);
}
```

Compiler output:

```text
ours.cpp:10:25: warning: temporary whose address is used as value of local variable 'sv' will be destroyed at the end of the full-expression [-Wdangling]
   10 |   std::string_view sv = s + "World\n";
      |                         ^~~~~~~~~~~~~
ours.cpp:10:25: error: temporary object does not live long enough [-Werror,-Wlifetime-safety-use-after-scope]
   10 |   std::string_view sv = s + "World\n";
      |                         ^~~~~~~~~~~~~
ours.cpp:10:29: note: temporary object is destroyed here
   10 |   std::string_view sv = s + "World\n";
      |                             ^
ours.cpp:11:11: note: later used here
   11 |   println(sv);
      |           ^~
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,8 +1,12 @@
-#feature on safety
-#include <std2.h>
+// Circle 23: string_view bound to the temporary from s + "World\n", used after the temporary dies.
+#include <cstdio>
+#include <string>
+#include <string_view>
 
-int main() safe {
-  std2::string s("Hellooooooooooooooo ");
-  std2::string_view sv = s + "World\n";
+static void println(std::string_view sv) { std::printf("%s\n", std::string(sv).c_str()); }
+
+int main() {
+  std::string s("Hellooooooooooooooo ");
+  std::string_view sv = s + "World\n";
   println(sv);
-}
\ No newline at end of file
+}
```
