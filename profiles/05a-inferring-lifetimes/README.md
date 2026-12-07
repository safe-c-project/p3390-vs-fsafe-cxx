# 05a. 2.2 Inferring lifetimes

From Sean Baxter's [Why Safety Profiles Failed](https://www.circle-lang.org/draft-profiles.html); the reference verdict is the one the paper says a sound checker must give.

| | Baxter's verdict | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | accepts |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | warns |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | warns |
| Profiles (per the paper) | rejects |

**Result:** expressed differently, same verdict.

f4 marked static: the compiler infers from its body that the result borrows only map, so no annotation is needed (#54). Left external (ours-external.cpp) it still needs [[clang::lifetimebound]] on map, because callers in other files cannot see the body.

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

## Variant ours-external.cpp (rejects)

```cpp
// Baxter 05, r4: f4 result outlives the temporary key; safe.
// (Paper writes int& r4, which does not compile against const int&; const added.)
#include <map>
const int& f4(std::map<int, int>& map, const int& key) {
  return map[key];
}
int main() {
  std::map<int, int> map;
  const int& r4 = f4(map, 40);
  int x = r4;
  return x;
}
```

Compiler output:

```text
ours-external.cpp:4:38: error: parameter in intra-TU function should be marked [[clang::lifetimebound]] [-Werror,-Wlifetime-safety-intra-tu-suggestions]
    4 | const int& f4(std::map<int, int>& map, const int& key) {
      |               ~~~~~~~~~~~~~~~~~~~~~~~^
      |                                       [[clang::lifetimebound]]
ours-external.cpp:5:10: note: param returned here
    5 |   return map[key];
      |          ^~~~~~~~
ours-external.cpp:4:12: note: or make the function static (or put it in an anonymous namespace); Safe C++ then takes what its result borrows from its body
    4 | const int& f4(std::map<int, int>& map, const int& key) {
      |            ^
ours-external.cpp:9:27: error: temporary object does not live long enough [-Werror,-Wlifetime-safety-use-after-scope]
    9 |   const int& r4 = f4(map, 40);
```

## -fsafe-cxx version (accepts)

```cpp
// Baxter 05, r4: f4 result outlives the temporary key; safe.
// (Paper writes int& r4, which does not compile against const int&; const added.)
#include <map>
static const int& f4(std::map<int, int>& map, const int& key) {
  return map[key];
}
int main() {
  std::map<int, int> map;
  const int& r4 = f4(map, 40);
  int x = r4;
  return x;
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,24 +1,12 @@
+// Baxter 05, r4: f4 result outlives the temporary key; safe.
+// (Paper writes int& r4, which does not compile against const int&; const added.)
+#include <map>
+static const int& f4(std::map<int, int>& map, const int& key) {
+  return map[key];
+}
 int main() {
   std::map<int, int> map;
-
-  // r4 is constrained by lifetimes of map and 40.
-  int& r4 = f4(map, 40);
-
-  // *Incorrectly* rejects usage of r4. r4 is constrained to the lifetime
-  // of the temporary 40, which expired at the end of the above statement.
+  const int& r4 = f4(map, 40);
   int x = r4;
-
-  // r5 is constrained by lifetimes of 50 and 51.
-  const int& r5 = f5(50, 51);
-
-  // *Correctly* rejects usage of r5. The reference refers to one of the
-  // two expired temporaries. This use would be a use-after-free.
-  int y = r5;
-
-  // r6 is constrained by the lifetime of 60.
-  const int& r6 = f6(60);
-
-  // *Incorrectly* rejects usage of r6.
-  // The return reference r6 should not be constrained by the lifetime of 60.
-  int z = r6;
-}
\ No newline at end of file
+  return x;
+}
```
