# 52. 2.2.11 Lifetimes and templates

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.2.11 Lifetimes and templates.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | not-code | rejects |

**Result:** no -fsafe-cxx form.

A proposed design that Circle does not implement: int^/_ binds a placeholder lifetime that type traits can see, and T/0 strips it. C++ references carry no lifetime, so only the unbound half can be written; we refuse even that, because Obj<int&> obj2 counts as a class holding a borrow although Obj has no fields.

**What Circle can say that -fsafe-cxx cannot:** Telling a type trait whether a borrow type carries a bound lifetime.

## Circle (from the proposal)

```cpp
// Types are unbound
static_assert(std::is_same_v<int^, int^> == true);

// Template arguments have bound placeholder lifetimes. These get replaced
// with template lifetime parameters, and the resulting types compare
// differently.
static_assert(std::is_same_v<int^/_, int^/_> == false);

template<typename T>
struct Obj {
  // Ill-formed if T has bound lifetimes.
  static_assert(std::is_same_v<T, int^>);    // #1

  // /0 strips lifetime arguments from types.
  static_assert(std::is_same_v<T/0, int^>);  // #2
};

Obj<int^/_> obj1;  // Ill-formed at #1. Well-formed at #2.
Obj<int^>   obj2;  // Well-formed at #1 and #2.
```

## -fsafe-cxx version (rejects)

```cpp
// Circle 52 (proposed design): int^/_ binds a placeholder lifetime that type traits can see.
// C++ reference types carry no lifetime, so only the unbound half can be written.
#include <type_traits>

// Types are unbound.
static_assert(std::is_same_v<int &, int &> == true);

template <typename T> struct Obj {
  static_assert(std::is_same_v<T, int &>); // #1
};

int main() { Obj<int &> obj2; }
```

Compiler output:

```text
ours.cpp:12:25: error: a variable whose type holds a borrow inside a class is not allowed in Safe C++; keep the reference, view or iterator in a variable of its own
   12 | int main() { Obj<int &> obj2; }
      |                         ^
ours.cpp:12:25: error: a temporary of a class that holds a borrow is not allowed in Safe C++; the checker cannot follow the borrow inside it; pass the reference, view or iterator itself
2 errors generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,19 +1,12 @@
-// Types are unbound
-static_assert(std::is_same_v<int^, int^> == true);
+// Circle 52 (proposed design): int^/_ binds a placeholder lifetime that type traits can see.
+// C++ reference types carry no lifetime, so only the unbound half can be written.
+#include <type_traits>
 
-// Template arguments have bound placeholder lifetimes. These get replaced
-// with template lifetime parameters, and the resulting types compare
-// differently.
-static_assert(std::is_same_v<int^/_, int^/_> == false);
+// Types are unbound.
+static_assert(std::is_same_v<int &, int &> == true);
 
-template<typename T>
-struct Obj {
-  // Ill-formed if T has bound lifetimes.
-  static_assert(std::is_same_v<T, int^>);    // #1
-
-  // /0 strips lifetime arguments from types.
-  static_assert(std::is_same_v<T/0, int^>);  // #2
+template <typename T> struct Obj {
+  static_assert(std::is_same_v<T, int &>); // #1
 };
 
-Obj<int^/_> obj1;  // Ill-formed at #1. Well-formed at #2.
-Obj<int^>   obj2;  // Well-formed at #1 and #2.
\ No newline at end of file
+int main() { Obj<int &> obj2; }
```
