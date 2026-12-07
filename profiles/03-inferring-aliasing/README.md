# 03. 2.1 Inferring aliasing

From Sean Baxter's [Why Safety Profiles Failed](https://www.circle-lang.org/draft-profiles.html); the reference verdict is the one the paper says a sound checker must give.

| | Baxter's verdict | -fsafe-cxx |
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

Write after free through x when x is vec[0]; refused at the call.

## Original

```cpp
#include <vector>
#include <iostream>

void func(std::vector<int>& vec, int& x) {
  vec.push_back(1);
  x = 2;  // A write-after-free when x is a member of vec!
}

int main() {
  std::vector<int> vec;
  vec.push_back(1);
  func(vec, vec[0]);

  std::cout<< vec[0]<< "\n";
  std::cout<< vec[1]<< "\n";
}
```

## -fsafe-cxx version (rejects)

```cpp
// Baxter 03: write after free when x is an element of vec.
#include <vector>
#include <iostream>
void func(std::vector<int>& vec, int& x) {
  vec.push_back(1);
  x = 2;
}
int main() {
  std::vector<int> vec;
  vec.push_back(1);
  func(vec, vec[0]);
  std::cout << vec[0] << "\n";
  std::cout << vec[1] << "\n";
}
```

Compiler output:

```text
ours.cpp:11:13: error: an argument that overlaps a mutable reference argument is not allowed in Safe C++; pass the object once, or copy what the call needs first
   11 |   func(vec, vec[0]);
      |             ^
ours.cpp:11:13: error: this points into 'vec', which a later call may move or free before this is used
   11 |   func(vec, vec[0]);
      |             ^~~
ours.cpp:11:3: note: this call may move or free what 'vec' holds
   11 |   func(vec, vec[0]);
      |   ^~~~~~~~~~~~~~~~~
ours.cpp:11:13: note: this is used here; keep an index instead of a reference, iterator or view, or take it again after the call
   11 |   func(vec, vec[0]);
      |             ^~~~~~
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,16 +1,14 @@
+// Baxter 03: write after free when x is an element of vec.
 #include <vector>
 #include <iostream>
-
 void func(std::vector<int>& vec, int& x) {
   vec.push_back(1);
-  x = 2;  // A write-after-free when x is a member of vec!
+  x = 2;
 }
-
 int main() {
   std::vector<int> vec;
   vec.push_back(1);
   func(vec, vec[0]);
-
-  std::cout<< vec[0]<< "\n";
-  std::cout<< vec[1]<< "\n";
-}
\ No newline at end of file
+  std::cout << vec[0] << "\n";
+  std::cout << vec[1] << "\n";
+}
```
