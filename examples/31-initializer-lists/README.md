# 31. 2.2.3 Initializer lists

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.2.3 Initializer lists.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | rejects | rejects |

**Result:** same verdict as Circle.

initializer_list assigned from a braced list then used; refused by type ban on initializer_list variables (ours-int.cpp with int elements is refused the same way).

## Circle (from the proposal)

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
ours-int.cpp:7:30: error: a variable whose type holds a borrow inside a class is not allowed in Safe C++; keep the reference, view or iterator in a variable of its own
    7 |   std::initializer_list<int> initlist;
      |                              ^
ours-int.cpp:7:30: error: a temporary of a class that holds a borrow is not allowed in Safe C++; the checker cannot follow the borrow inside it; pass the reference, view or iterator itself
2 errors generated.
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
ours.cpp:11:43: error: a variable whose type holds a borrow inside a class is not allowed in Safe C++; keep the reference, view or iterator in a variable of its own
   11 |   std::initializer_list<std::string_view> initlist;
      |                                           ^
ours.cpp:11:43: error: a temporary of a class that holds a borrow is not allowed in Safe C++; the checker cannot follow the borrow inside it; pass the reference, view or iterator itself
ours.cpp:14:14: error: an initializer list of references, views or iterators is not allowed in Safe C++; pass them one by one, or put owned values in the list
   14 |   initlist = {s, t, s, t};
      |              ^
ours.cpp:15:33: error: a variable whose type holds a borrow inside a class is not allowed in Safe C++; keep the reference, view or iterator in a variable of its own
   15 |   std::vector<std::string_view> vec(initlist);
      |                                 ^
ours.cpp:15:33: error: a temporary of a class that holds a borrow is not allowed in Safe C++; the checker cannot follow the borrow inside it; pass the reference, view or iterator itself
5 errors generated.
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
