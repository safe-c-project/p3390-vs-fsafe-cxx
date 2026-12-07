# 06. 2.2 Inferring lifetimes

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

**Result:** expressed differently, same verdict.

f4 marked static: the compiler infers from its body that the result borrows only map, so no annotation is needed (#54). Left external (ours-external.cpp) it still needs [[clang::lifetimebound]] on map, because callers in other files cannot see the body.

## Original

```cpp
#include <map>
#include <utility>

const int& f4(std::map<int, int>& map, const int& key) {
  return map[key];
}

int main() {
  std::map<int, int> map;
  const int& ref = f4(map, 200);
  int x = ref;
}
```

## Variant ours-external.cpp (rejects)

```cpp
// Baxter 06: the -Wlifetime false positive; f4 result does not depend on the key temporary.
#include <map>
#include <utility>
const int& f4(std::map<int, int>& map, const int& key) {
  return map[key];
}
int main() {
  std::map<int, int> map;
  const int& ref = f4(map, 200);
  int x = ref;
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
ours-external.cpp:9:28: error: temporary object does not live long enough [-Werror,-Wlifetime-safety-use-after-scope]
    9 |   const int& ref = f4(map, 200);
```

## -fsafe-cxx version (accepts)

```cpp
// Baxter 06: the -Wlifetime false positive; f4 result does not depend on the key temporary.
#include <map>
#include <utility>
static const int& f4(std::map<int, int>& map, const int& key) {
  return map[key];
}
int main() {
  std::map<int, int> map;
  const int& ref = f4(map, 200);
  int x = ref;
  return x;
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,12 +1,12 @@
+// Baxter 06: the -Wlifetime false positive; f4 result does not depend on the key temporary.
 #include <map>
 #include <utility>
-
-const int& f4(std::map<int, int>& map, const int& key) {
+static const int& f4(std::map<int, int>& map, const int& key) {
   return map[key];
 }
-
 int main() {
   std::map<int, int> map;
   const int& ref = f4(map, 200);
   int x = ref;
-}
\ No newline at end of file
+  return x;
+}
```
