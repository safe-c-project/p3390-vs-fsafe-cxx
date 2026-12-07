# 29. 2.2.3 Initializer lists

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)).

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | rejects |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** we reject a bug Circle compiles unchecked (legacy code).

legacy C++ Circle compiles unchecked (UB); we reject, but by the type ban on initializer_list (and vector<string_view>), not by tracking the dead backing array.

## Original

```cpp
#include <vector>
#include <string_view>
#include <iostream>

using namespace std;

int main() {
  initializer_list<string_view> initlist1;
  initializer_list<string_view> initlist2;

  string s = "Hello";
  string t = "World";

  // initializer lists holds dangling pointers into backing array.
  initlist1 = { s, s, s, s };
  initlist2 = { t, t, t, t };

  // Prints like normal.
  vector<string_view> vec(initlist1);
  for(string_view sv : vec)
    cout<< sv<< "\n";

  // Catastrophe.
  vec = initlist2;
  for(string_view sv : vec)
    cout<< sv<< "\n";
}
```

## -fsafe-cxx version (rejects)

```cpp
// Circle 29 (legacy C++): initializer_list assigned from braced lists; backing arrays die at end of statement.
#include <iostream>
#include <string_view>
#include <vector>

using namespace std;

int main() {
  initializer_list<string_view> initlist1;
  initializer_list<string_view> initlist2;

  string s = "Hello";
  string t = "World";

  initlist1 = {s, s, s, s};
  initlist2 = {t, t, t, t};

  vector<string_view> vec(initlist1);
  for (string_view sv : vec)
    cout << sv << "\n";

  vec = initlist2;
  for (string_view sv : vec)
    cout << sv << "\n";
}
```

Compiler output:

```text
ours.cpp:9:33: error: a variable whose type holds a borrow inside a class is not allowed in Safe C++; keep the reference, view or iterator in a variable of its own
    9 |   initializer_list<string_view> initlist1;
      |                                 ^
ours.cpp:9:33: error: a temporary of a class that holds a borrow is not allowed in Safe C++; the checker cannot follow the borrow inside it; pass the reference, view or iterator itself
ours.cpp:10:33: error: a variable whose type holds a borrow inside a class is not allowed in Safe C++; keep the reference, view or iterator in a variable of its own
   10 |   initializer_list<string_view> initlist2;
      |                                 ^
ours.cpp:10:33: error: a temporary of a class that holds a borrow is not allowed in Safe C++; the checker cannot follow the borrow inside it; pass the reference, view or iterator itself
ours.cpp:15:15: error: an initializer list of references, views or iterators is not allowed in Safe C++; pass them one by one, or put owned values in the list
   15 |   initlist1 = {s, s, s, s};
      |               ^
ours.cpp:16:15: error: an initializer list of references, views or iterators is not allowed in Safe C++; pass them one by one, or put owned values in the list
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,6 +1,7 @@
-#include <vector>
-#include <string_view>
+// Circle 29 (legacy C++): initializer_list assigned from braced lists; backing arrays die at end of statement.
 #include <iostream>
+#include <string_view>
+#include <vector>
 
 using namespace std;
 
@@ -11,17 +12,14 @@
   string s = "Hello";
   string t = "World";
 
-  // initializer lists holds dangling pointers into backing array.
-  initlist1 = { s, s, s, s };
-  initlist2 = { t, t, t, t };
+  initlist1 = {s, s, s, s};
+  initlist2 = {t, t, t, t};
 
-  // Prints like normal.
   vector<string_view> vec(initlist1);
-  for(string_view sv : vec)
-    cout<< sv<< "\n";
+  for (string_view sv : vec)
+    cout << sv << "\n";
 
-  // Catastrophe.
   vec = initlist2;
-  for(string_view sv : vec)
-    cout<< sv<< "\n";
-}
\ No newline at end of file
+  for (string_view sv : vec)
+    cout << sv << "\n";
+}
```
