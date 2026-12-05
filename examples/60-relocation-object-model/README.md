# 60. 2.4 Relocation object model

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.4 Relocation object model.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | rejects | rejects |

**Result:** no -fsafe-cxx form.

rel refuses to relocate out of a tuple element reached through get, a runtime array subscript, and a global's subobject, since none is an owned place. std::move leaves a valid object, so C++ has nothing to refuse in the first two and we accept them; our only error is the ban on a mutable global, which Circle's non-safe main here does not apply.

**What Circle can say that -fsafe-cxx cannot:** Relocation, a move that ends the source object, with errors when the source is not an owned place.

## Circle (from the proposal)

```cpp
#feature on safety
#include <tuple>

struct Pair {
  int x, y;
};

Pair g { 10, 20 };

int main() {
  // Relocate from an std::tuple element.
  auto tup = std::make_tuple(5, 1.619);
  int x = rel *get<0>(&tup);

  // Relocate from runtime subscript.
  int data[5] { };
  int index = 1;
  int y = rel data[index];

  // Relocate from subobject of a global.
  int gy = rel g.y;
}
```

## -fsafe-cxx version (rejects)

```cpp
// Circle 60: rel refuses to relocate out of a tuple element (via get), a runtime array subscript
// and a global's subobject. std::move leaves a valid object behind, so C++ has nothing to refuse there.
#include <array>
#include <tuple>
#include <utility>

struct Pair {
  int x = 0, y = 0;
};

Pair g{10, 20};

int main() {
  // Move from an std::tuple element.
  auto tup = std::make_tuple(5, 1.619);
  int x = std::move(std::get<0>(tup));

  // Move from a runtime subscript (std::array: C arrays are banned outright).
  std::array<int, 5> data{};
  int index = 1;
  int y = std::move(data[index]);

  // Move from a subobject of a global.
  int gy = std::move(g.y);
}
```

Compiler output:

```text
ours.cpp:11:6: error: a mutable global or static variable is not allowed in Safe C++; pass it as a parameter, or make it const
   11 | Pair g{10, 20};
      |      ^
1 error generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,22 +1,25 @@
-#feature on safety
+// Circle 60: rel refuses to relocate out of a tuple element (via get), a runtime array subscript
+// and a global's subobject. std::move leaves a valid object behind, so C++ has nothing to refuse there.
+#include <array>
 #include <tuple>
+#include <utility>
 
 struct Pair {
-  int x, y;
+  int x = 0, y = 0;
 };
 
-Pair g { 10, 20 };
+Pair g{10, 20};
 
 int main() {
-  // Relocate from an std::tuple element.
+  // Move from an std::tuple element.
   auto tup = std::make_tuple(5, 1.619);
-  int x = rel *get<0>(&tup);
+  int x = std::move(std::get<0>(tup));
 
-  // Relocate from runtime subscript.
-  int data[5] { };
+  // Move from a runtime subscript (std::array: C arrays are banned outright).
+  std::array<int, 5> data{};
   int index = 1;
-  int y = rel data[index];
+  int y = std::move(data[index]);
 
-  // Relocate from subobject of a global.
-  int gy = rel g.y;
-}
\ No newline at end of file
+  // Move from a subobject of a global.
+  int gy = std::move(g.y);
+}
```
