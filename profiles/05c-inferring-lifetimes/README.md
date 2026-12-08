# 05c. 2.2 Inferring lifetimes

From Sean Baxter's [Why Safety Profiles Failed](https://www.circle-lang.org/draft-profiles.html); the reference verdict is the one the paper says a sound checker must give.

| | Baxter's verdict | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | rejects |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | warns |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | warns |
| Profiles (per the paper) | rejects |

**Result:** we reject safe code.

r6 = f6(60) is safe; refused at f6s mutable static (same cause as 04c), not at the use.

**Accepted rewrite:** [ours-rewrite.cpp](ours-rewrite.cpp). the map is a local of main passed to f6 instead of a mutable function-local static, and f6 is static so its result is inferred from its body (it borrows from the map, not the temporary key). Safe Rust, on the original shape: refuses.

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

## Variant ours-rewrite.cpp (accepts)

```cpp
// Baxter 05, r6, rewritten: the map lives in main and is passed to f6 instead of being a function-local static.
#include <map>
static const int& f6(std::map<int, int>& map, const int& key) {
  return map[key];
}
int main() {
  std::map<int, int> map;
  const int& r6 = f6(map, 60);
  int z = r6;
  return z;
}
```

## -fsafe-cxx version (rejects)

```cpp
// Baxter 05, r6: f6 result refers to a static map, not the temporary key; safe.
#include <map>
const int& f6(const int& key) {
  static std::map<int, int> map;
  return map[key];
}
int main() {
  const int& r6 = f6(60);
  int z = r6;
  return z;
}
```

Compiler output:

```text
ours.cpp:4:29: error: a mutable global or static variable is not allowed in Safe C++; pass it as a parameter, or make it const
    4 |   static std::map<int, int> map;
      |                             ^
ours.cpp:8:22: error: temporary object does not live long enough [-Werror,-Wlifetime-safety-use-after-scope]
    8 |   const int& r6 = f6(60);
      |                      ^~
ours.cpp:8:24: note: temporary object is destroyed here
    8 |   const int& r6 = f6(60);
      |                        ^
ours.cpp:9:11: note: later used here
    9 |   int z = r6;
      |           ^~
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,24 +1,11 @@
+// Baxter 05, r6: f6 result refers to a static map, not the temporary key; safe.
+#include <map>
+const int& f6(const int& key) {
+  static std::map<int, int> map;
+  return map[key];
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
-  const int& r5 = f5(50, 51);
-
-  // *Correctly* rejects usage of r5. The reference refers to one of the
-  // two expired temporaries. This use would be a use-after-free.
-  int y = r5;
-
-  // r6 is constrained by the lifetime of 60.
   const int& r6 = f6(60);
-
-  // *Incorrectly* rejects usage of r6.
-  // The return reference r6 should not be constrained by the lifetime of 60.
   int z = r6;
-}
\ No newline at end of file
+  return z;
+}
```
