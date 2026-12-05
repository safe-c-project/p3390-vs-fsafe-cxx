# 06. 2.2 Inferring lifetimes

From Sean Baxter's [Why Safety Profiles Failed](https://www.circle-lang.org/draft-profiles.html); the reference verdict is the one the paper says a sound checker must give.

| | Baxter's verdict | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | rejects |

**Result:** we reject safe code.

Same as 05a, the -Wlifetime false positive in the paper; one [[clang::lifetimebound]] on map makes it compile, and then the use is not flagged (unlike -Wlifetime).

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

## -fsafe-cxx version (rejects)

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
ours.cpp:4:38: error: parameter in intra-TU function should be marked [[clang::lifetimebound]] [-Werror,-Wlifetime-safety-intra-tu-suggestions]
    4 | const int& f4(std::map<int, int>& map, const int& key) {
      |               ~~~~~~~~~~~~~~~~~~~~~~~^
      |                                       [[clang::lifetimebound]]
ours.cpp:5:10: note: param returned here
    5 |   return map[key];
      |          ^~~~~~~~
ours.cpp:4:12: note: or make the function static (or put it in an anonymous namespace); Safe C++ then takes what its result borrows from its body
    4 | const int& f4(std::map<int, int>& map, const int& key) {
      |            ^
ours.cpp:9:28: error: temporary object does not live long enough [-Werror,-Wlifetime-safety-use-after-scope]
    9 |   const int& ref = f4(map, 200);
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
 const int& f4(std::map<int, int>& map, const int& key) {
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
