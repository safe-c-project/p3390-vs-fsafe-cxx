# 16. 2.1.3 The unsafe type qualifier

From the Safe C++ proposal, P3390 ([paper](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)).

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | accepts |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** same verdict.

legacy std::string in a vector, append via operator[]; we need no qualifier since std:: is trusted; runs.

## Original

```cpp
#feature on safety
#include <std2.h>
#include <string>

int main() safe {
  // Requires unsafe type specifier because std::string's dtor is unsafe.
  std2::vector<unsafe std::string> vec { };

  // Construct an std::string from a const char* (unsafe)
  // Pass by relocation (unsafe)
  mut vec.push_back("Hello unsafe type qualifier!");

  // Append Bar to the end of Foo (unsafe)
  mut vec[0] += "Another unsafe string";

  std2::println(vec[0]);
}
```

## -fsafe-cxx version (accepts)

```cpp
// Circle 16: legacy std::string held in the safe vector; push_back, append through operator[], print.
#include <cstdio>
#include <string>
#include <vector>

int main() {
  std::vector<std::string> vec{};
  vec.push_back("Hello unsafe type qualifier!");
  vec[0] += "Another unsafe string";
  std::printf("%s\n", vec[0].c_str());
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,17 +1,11 @@
-#feature on safety
-#include <std2.h>
+// Circle 16: legacy std::string held in the safe vector; push_back, append through operator[], print.
+#include <cstdio>
 #include <string>
+#include <vector>
 
-int main() safe {
-  // Requires unsafe type specifier because std::string's dtor is unsafe.
-  std2::vector<unsafe std::string> vec { };
-
-  // Construct an std::string from a const char* (unsafe)
-  // Pass by relocation (unsafe)
-  mut vec.push_back("Hello unsafe type qualifier!");
-
-  // Append Bar to the end of Foo (unsafe)
-  mut vec[0] += "Another unsafe string";
-
-  std2::println(vec[0]);
-}
\ No newline at end of file
+int main() {
+  std::vector<std::string> vec{};
+  vec.push_back("Hello unsafe type qualifier!");
+  vec[0] += "Another unsafe string";
+  std::printf("%s\n", vec[0].c_str());
+}
```
