# 05b. 2.2 Inferring lifetimes

From Sean Baxter's [Why Safety Profiles Failed](https://www.circle-lang.org/draft-profiles.html); the reference verdict is the one the paper says a sound checker must give.

| | Baxter's verdict | -fsafe-cxx |
|---|---|---|
| Verdict | rejects | rejects |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | warns |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | warns |
| Profiles (per the paper) | rejects |

**Result:** same verdict.

r5 = f5(50, 51) dangles; refused as use after scope.

## Original

```cpp
int main() {
  std::map<int, int> map;

  // r4 is constrained by lifetimes of map and 40.
  int& r4 = f4(map, 40);

  // *Incorrectly* rejects usage of r4. r4 is constrained to the lifetime
  // of the temporary 40, which expired at the end of the above statement.
  int x = r4;

  // r5 is constrained by lifetimes of 50 and 51.
  const int& r5 = f5(50, 51);

  // *Correctly* rejects usage of r5. The reference refers to one of the
  // two expired temporaries. This use would be a use-after-free.
  int y = r5;

  // r6 is constrained by the lifetime of 60.
  const int& r6 = f6(60);

  // *Incorrectly* rejects usage of r6.
  // The return reference r6 should not be constrained by the lifetime of 60.
  int z = r6;
}
```

## -fsafe-cxx version (rejects)

```cpp
// Baxter 05, r5: f5 returns a reference to an expired temporary; use after free.
#include <algorithm>
const int& f5(const int& x, const int& y) {
  return std::min(x, y);
}
int main() {
  const int& r5 = f5(50, 51);
  int y = r5;
  return y;
}
```

Compiler output:

```text
ours.cpp:7:22: warning: temporary bound to local reference 'r5' will be destroyed at the end of the full-expression [-Wdangling]
    7 |   const int& r5 = f5(50, 51);
      |                      ^~
ours.cpp:7:26: warning: temporary bound to local reference 'r5' will be destroyed at the end of the full-expression [-Wdangling]
    7 |   const int& r5 = f5(50, 51);
      |                          ^~
ours.cpp:7:26: error: temporary object does not live long enough [-Werror,-Wlifetime-safety-use-after-scope]
    7 |   const int& r5 = f5(50, 51);
      |                          ^~
ours.cpp:7:28: note: temporary object is destroyed here
    7 |   const int& r5 = f5(50, 51);
      |                            ^
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,24 +1,10 @@
+// Baxter 05, r5: f5 returns a reference to an expired temporary; use after free.
+#include <algorithm>
+const int& f5(const int& x, const int& y) {
+  return std::min(x, y);
+}
 int main() {
-  std::map<int, int> map;
-
-  // r4 is constrained by lifetimes of map and 40.
-  int& r4 = f4(map, 40);
-
-  // *Incorrectly* rejects usage of r4. r4 is constrained to the lifetime
-  // of the temporary 40, which expired at the end of the above statement.
-  int x = r4;
-
-  // r5 is constrained by lifetimes of 50 and 51.
   const int& r5 = f5(50, 51);
-
-  // *Correctly* rejects usage of r5. The reference refers to one of the
-  // two expired temporaries. This use would be a use-after-free.
   int y = r5;
-
-  // r6 is constrained by the lifetime of 60.
-  const int& r6 = f6(60);
-
-  // *Incorrectly* rejects usage of r6.
-  // The return reference r6 should not be constrained by the lifetime of 60.
-  int z = r6;
-}
\ No newline at end of file
+  return y;
+}
```
