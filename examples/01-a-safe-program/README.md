# 01. 1.3 A safe program

From the Safe C++ proposal, P3390 ([paper](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)).

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | rejects | rejects |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | warns |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** same verdict.

push_back on the vector inside a range-for over it (iterator invalidation).

## Original

```cpp
#feature on safety
#include <std2.h>

int main() safe {
  std2::vector<int> vec { 11, 15, 20 };

  for(int x : vec) {
    // Ill-formed. mutate of vec invalidates iterator in ranged-for.
    if(x % 2)
      mut vec.push_back(x);

    std2::println(x);
  }
}
```

## -fsafe-cxx version (rejects)

```cpp
// Circle 01: push_back inside range-for over the same vector (iterator invalidation).
#include <cstdio>
#include <vector>

int main() {
  std::vector<int> vec{11, 15, 20};
  for (int x : vec) {
    if (x % 2)
      vec.push_back(x);
    std::printf("%d\n", x);
  }
}
```

Compiler output:

```text
ours.cpp:7:16: error: the range-for loop's iterator points into 'vec', which a later call may move or free before the range-for loop's iterator is used
    7 |   for (int x : vec) {
      |                ^~~
ours.cpp:9:11: note: this call may move or free what 'vec' holds
    9 |       vec.push_back(x);
      |       ~~~~^~~~~~~~~~~~
ours.cpp:7:14: note: the range-for loop's iterator is used here; loop over indexes instead, or collect the changes and make them after the loop
    7 |   for (int x : vec) {
      |              ^
note: 46 function bodies with errors were not checked for nullable pointers, locks or lifetimes, and may have more errors
1 error generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,14 +1,12 @@
-#feature on safety
-#include <std2.h>
+// Circle 01: push_back inside range-for over the same vector (iterator invalidation).
+#include <cstdio>
+#include <vector>
 
-int main() safe {
-  std2::vector<int> vec { 11, 15, 20 };
-
-  for(int x : vec) {
-    // Ill-formed. mutate of vec invalidates iterator in ranged-for.
-    if(x % 2)
-      mut vec.push_back(x);
-
-    std2::println(x);
+int main() {
+  std::vector<int> vec{11, 15, 20};
+  for (int x : vec) {
+    if (x % 2)
+      vec.push_back(x);
+    std::printf("%d\n", x);
   }
-}
\ No newline at end of file
+}
```
