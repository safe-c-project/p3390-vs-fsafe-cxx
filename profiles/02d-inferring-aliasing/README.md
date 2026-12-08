# 02d. 2.1 Inferring aliasing

From Sean Baxter's [Why Safety Profiles Failed](https://www.circle-lang.org/draft-profiles.html); the reference verdict is the one the paper says a sound checker must give.

| | Baxter's verdict | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | rejects |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |
| Profiles (per the paper) | rejects |

**Result:** we reject safe code.

f3(vec1, vec1[2]) is safe (push_back(const T&) handles self-reference) but our overlap rule refuses it, exactly the Profiles false positive Baxter names.

**Accepted rewrite:** [ours-rewrite.cpp](ours-rewrite.cpp). vec1[2] is copied into a local before the call, so no argument overlaps the mutable vector reference. Safe Rust, on the original shape: refuses.

## Original

```cpp
int main() {
  std::vector<int> vec1, vec2;

  // *Incorrectly* permits call.
  // UB, because the iterators point into different containers.
  f1(vec1.begin(), vec2.end());

  // *Incorrectly* rejects call.
  // This is the correct usage, but mutable aliasing prevents compilation.
  f1(vec1.begin(), vec1.end());

  // *Correctly* rejects call.
  f2(vec1, vec1[2]);

  // *Incorrectly* rejects call.
  f3(vec1, vec1[2]);
}
```

## Variant ours-rewrite.cpp (accepts)

```cpp
// Baxter 02, call #4, rewritten: the element is copied before the call, so no argument aliases the mutable one.
#include <vector>
void f3(std::vector<int>& vec, const int& x) {
  vec.push_back(x);
}
int main() {
  std::vector<int> vec1{1, 2, 3}, vec2;
  int x = vec1[2];
  f3(vec1, x);
}
```

## -fsafe-cxx version (rejects)

```cpp
// Baxter 02, call #4: f3(vec1, vec1[2]); push_back(const T&) handles the alias.
#include <vector>
void f3(std::vector<int>& vec, const int& x) {
  vec.push_back(x);
}
int main() {
  std::vector<int> vec1{1, 2, 3}, vec2;
  f3(vec1, vec1[2]);
}
```

Compiler output:

```text
ours.cpp:8:12: error: an argument that overlaps a mutable reference argument is not allowed in Safe C++; pass the object once, or copy what the call needs first
    8 |   f3(vec1, vec1[2]);
      |            ^
ours.cpp:8:12: error: this points into 'vec1', which a later call may move or free before this is used
    8 |   f3(vec1, vec1[2]);
      |            ^~~~
ours.cpp:8:3: note: this call may move or free what 'vec1' holds
    8 |   f3(vec1, vec1[2]);
      |   ^~~~~~~~~~~~~~~~~
ours.cpp:8:12: note: this is used here; keep an index instead of a reference, iterator or view, or take it again after the call
    8 |   f3(vec1, vec1[2]);
      |            ^~~~~~~
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,17 +1,9 @@
+// Baxter 02, call #4: f3(vec1, vec1[2]); push_back(const T&) handles the alias.
+#include <vector>
+void f3(std::vector<int>& vec, const int& x) {
+  vec.push_back(x);
+}
 int main() {
-  std::vector<int> vec1, vec2;
-
-  // *Incorrectly* permits call.
-  // UB, because the iterators point into different containers.
-  f1(vec1.begin(), vec2.end());
-
-  // *Incorrectly* rejects call.
-  // This is the correct usage, but mutable aliasing prevents compilation.
-  f1(vec1.begin(), vec1.end());
-
-  // *Correctly* rejects call.
-  f2(vec1, vec1[2]);
-
-  // *Incorrectly* rejects call.
+  std::vector<int> vec1{1, 2, 3}, vec2;
   f3(vec1, vec1[2]);
-}
\ No newline at end of file
+}
```
