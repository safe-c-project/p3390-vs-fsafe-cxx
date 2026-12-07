# compile-fail/vector2. compile-fail

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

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

Iterator outlives its vector, then is dereferenced and advanced.

## Original

```cpp
#feature on safety

#include <std2.h>

int main() {
  std2::slice_iterator<int> it;
  {
    std2::vector<int> vec = { 1, 2, 3, 4, 5 };
    it = vec^.iter();
  }
  it^.next();
}
```

## -fsafe-cxx version (rejects)

```cpp
// Port of compile-fail/vector2: an iterator outlives its vector and is then advanced
// (slice_iterator::next reads the element and steps).
#include <vector>
int main() {
  std::vector<int>::iterator it;
  {
    std::vector<int> vec = {1, 2, 3, 4, 5};
    it = vec.begin();
  }
  (void)*it++;
}
```

Compiler output:

```text
ours.cpp:8:10: error: local variable 'vec' does not live long enough [-Werror,-Wlifetime-safety-use-after-scope]
    8 |     it = vec.begin();
      |          ^~~
ours.cpp:9:3: note: local variable 'vec' is destroyed here
    9 |   }
      |   ^
ours.cpp:10:10: note: later used here
   10 |   (void)*it++;
      |          ^~
1 error generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,12 +1,11 @@
-#feature on safety
-
-#include <std2.h>
-
+// Port of compile-fail/vector2: an iterator outlives its vector and is then advanced
+// (slice_iterator::next reads the element and steps).
+#include <vector>
 int main() {
-  std2::slice_iterator<int> it;
+  std::vector<int>::iterator it;
   {
-    std2::vector<int> vec = { 1, 2, 3, 4, 5 };
-    it = vec^.iter();
+    std::vector<int> vec = {1, 2, 3, 4, 5};
+    it = vec.begin();
   }
-  it^.next();
+  (void)*it++;
 }
```
