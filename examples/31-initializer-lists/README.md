# 31. 2.2.3 Initializer lists

From the Safe C++ proposal, P3390 ([paper](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)).

| | Circle | -fsafe-cxx |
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

initializer_list assigned from a braced list then used; refused by type ban on initializer_list variables (ours-int.cpp with int elements is refused the same way).

## Original

```cpp
#feature on safety
#include <std2.h>

using namespace std2;

int main() safe {
  initializer_list<string_view> initlist;

  string s{"Hello"};
  string t{"World"};

  // initializer lists holds dangling pointers into backing array.
  initlist = { s, t, s, t };

  // Borrow checker error. `use of initlist depends on expired loan`
  vector<string_view> vec(rel initlist);
  for(string_view sv : vec)
    println(sv);
}
```

## Variant ours-int.cpp (rejects)

```cpp
// Circle 31 with int elements: the same dangling backing array, without a borrow in the element type.
#include <cstdio>
#include <initializer_list>
#include <vector>

int main() {
  std::initializer_list<int> initlist;
  initlist = {1, 2, 3, 4};
  std::vector<int> vec(initlist);
  for (int v : vec)
    std::printf("%d\n", v);
}
```

Compiler output:

```text
ours-int.cpp:8:14: error: temporary object does not live long enough [-Werror,-Wlifetime-safety-use-after-scope]
    8 |   initlist = {1, 2, 3, 4};
      |              ^~~~~~~~~~~~
ours-int.cpp:8:25: note: temporary object is destroyed here
    8 |   initlist = {1, 2, 3, 4};
      |                         ^
ours-int.cpp:9:24: note: later used here
    9 |   std::vector<int> vec(initlist);
      |                        ^~~~~~~~
1 error generated.
```

## -fsafe-cxx version (rejects)

```cpp
// Circle 31: initializer_list assigned from a braced list, then used after its backing array died.
#include <cstdio>
#include <initializer_list>
#include <string>
#include <string_view>
#include <vector>

static void println(std::string_view sv) { std::printf("%s\n", std::string(sv).c_str()); }

int main() {
  std::initializer_list<std::string_view> initlist;
  std::string s{"Hello"};
  std::string t{"World"};
  initlist = {s, t, s, t};
  std::vector<std::string_view> vec(initlist);
  for (std::string_view sv : vec)
    println(sv);
}
```

Compiler output:

```text
ours.cpp:14:14: error: temporary object does not live long enough [-Werror,-Wlifetime-safety-use-after-scope]
   14 |   initlist = {s, t, s, t};
      |              ^~~~~~~~~~~~
ours.cpp:14:25: note: temporary object is destroyed here
   14 |   initlist = {s, t, s, t};
      |                         ^
ours.cpp:15:37: note: later used here
   15 |   std::vector<std::string_view> vec(initlist);
      |                                     ^~~~~~~~
ours.cpp:14:14: error: an initializer list of references, views or iterators is not allowed in Safe C++; pass them one by one, or put owned values in the list
   14 |   initlist = {s, t, s, t};
      |              ^
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,19 +1,18 @@
-#feature on safety
-#include <std2.h>
+// Circle 31: initializer_list assigned from a braced list, then used after its backing array died.
+#include <cstdio>
+#include <initializer_list>
+#include <string>
+#include <string_view>
+#include <vector>
 
-using namespace std2;
+static void println(std::string_view sv) { std::printf("%s\n", std::string(sv).c_str()); }
 
-int main() safe {
-  initializer_list<string_view> initlist;
-
-  string s{"Hello"};
-  string t{"World"};
-
-  // initializer lists holds dangling pointers into backing array.
-  initlist = { s, t, s, t };
-
-  // Borrow checker error. `use of initlist depends on expired loan`
-  vector<string_view> vec(rel initlist);
-  for(string_view sv : vec)
+int main() {
+  std::initializer_list<std::string_view> initlist;
+  std::string s{"Hello"};
+  std::string t{"World"};
+  initlist = {s, t, s, t};
+  std::vector<std::string_view> vec(initlist);
+  for (std::string_view sv : vec)
     println(sv);
-}
\ No newline at end of file
+}
```
