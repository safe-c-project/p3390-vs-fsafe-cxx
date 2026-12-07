# 02. 1.5.1 Lifetime safety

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

vector<string_view> keeps a view of an inner-scope string used after it dies.

## Original

```cpp
#feature on safety
#include <std2.h>

using namespace std2;

int main() safe {
  // Populate the vector with views with a nice mixture of lifetimes.
  vector<string_view> views { };

  // string_view with /static lifetime.
  mut views.push_back("From a string literal");

  // string_view with outer scope lifetime.
  string s1("From string object 1");
  mut views.push_back(s1);

  {
    // string_view with inner scope lifetime.
    string s2("From string object 2");
    mut views.push_back(s2);

    // s2 goes out of scope. views now holds dangling pointers into
    // out-of-scope data.
  }

  // Print the strings. s2 already fell out of scope, so this should
  // be a borrowck violation. `views` now contains objects that hold
  // dangling pointers.
  println("Printing from the outer scope:");
  for(string_view sv : views)
    println(sv);
}
```

## -fsafe-cxx version (rejects)

```cpp
// Circle 02: vector of string_views; one view points into a string that goes out of scope.
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

static void println(std::string_view sv) { std::printf("%s\n", std::string(sv).c_str()); }

int main() {
  std::vector<std::string_view> views{};
  views.push_back("From a string literal");
  std::string s1("From string object 1");
  views.push_back(s1);
  {
    std::string s2("From string object 2");
    views.push_back(s2);
  }
  println("Printing from the outer scope:");
  for (std::string_view sv : views)
    println(sv);
}
```

Compiler output:

```text
ours.cpp:16:21: error: local variable 's2' does not live long enough [-Werror,-Wlifetime-safety-use-after-scope]
   16 |     views.push_back(s2);
      |                     ^~
ours.cpp:17:3: note: local variable 's2' is destroyed here
   17 |   }
      |   ^
ours.cpp:19:28: note: later used here
   19 |   for (std::string_view sv : views)
      |                            ^
1 error generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,32 +1,21 @@
-#feature on safety
-#include <std2.h>
+// Circle 02: vector of string_views; one view points into a string that goes out of scope.
+#include <cstdio>
+#include <string>
+#include <string_view>
+#include <vector>
 
-using namespace std2;
+static void println(std::string_view sv) { std::printf("%s\n", std::string(sv).c_str()); }
 
-int main() safe {
-  // Populate the vector with views with a nice mixture of lifetimes.
-  vector<string_view> views { };
-
-  // string_view with /static lifetime.
-  mut views.push_back("From a string literal");
-
-  // string_view with outer scope lifetime.
-  string s1("From string object 1");
-  mut views.push_back(s1);
-
+int main() {
+  std::vector<std::string_view> views{};
+  views.push_back("From a string literal");
+  std::string s1("From string object 1");
+  views.push_back(s1);
   {
-    // string_view with inner scope lifetime.
-    string s2("From string object 2");
-    mut views.push_back(s2);
-
-    // s2 goes out of scope. views now holds dangling pointers into
-    // out-of-scope data.
+    std::string s2("From string object 2");
+    views.push_back(s2);
   }
-
-  // Print the strings. s2 already fell out of scope, so this should
-  // be a borrowck violation. `views` now contains objects that hold
-  // dangling pointers.
   println("Printing from the outer scope:");
-  for(string_view sv : views)
+  for (std::string_view sv : views)
     println(sv);
-}
\ No newline at end of file
+}
```
