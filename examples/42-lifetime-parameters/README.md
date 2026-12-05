# 42. 2.2.8 Lifetime parameters

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.2.8 Lifetime parameters.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | declaration | accepts |

**Result:** no -fsafe-cxx form.

A function template with `where a : b` on its two borrow parameters. The closest C++ template drops the where-clause and is accepted; example 43 already shows the call.

**What Circle can say that -fsafe-cxx cannot:** An outlives-constraint between two parameter lifetimes of a template.

## Circle (from the proposal)

```cpp
// A C++ declaration.
template<typename T>
void f/(a, b where a : b)(T^/a x, const T^/b y) { }
```

## -fsafe-cxx version (accepts)

```cpp
// Circle 42: function template f/(a, b where a : b)(T^/a x, const T^/b y).
// We have no lifetime parameters; the closest declaration drops the where-clause.
template <typename T> void f(T &x, const T &y) {}

int main() {
  int x = 1;
  int y = 2;
  f(x, y);
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,3 +1,9 @@
-// A C++ declaration.
-template<typename T>
-void f/(a, b where a : b)(T^/a x, const T^/b y) { }
\ No newline at end of file
+// Circle 42: function template f/(a, b where a : b)(T^/a x, const T^/b y).
+// We have no lifetime parameters; the closest declaration drops the where-clause.
+template <typename T> void f(T &x, const T &y) {}
+
+int main() {
+  int x = 1;
+  int y = 2;
+  f(x, y);
+}
```
