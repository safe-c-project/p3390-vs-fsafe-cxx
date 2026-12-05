# 41. 2.2.8 Lifetime parameters

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.2.8 Lifetime parameters.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | declaration | accepts |

**Result:** no -fsafe-cxx form.

F2 carries an outlives-constraint `a : b` between its two parameter lifetimes. We have no lifetime parameters, so the closest type is void(int&, int&) with the constraint dropped; it is accepted (a call through an F2 pointer would be refused, as in 39).

**What Circle can say that -fsafe-cxx cannot:** An outlives-constraint between two parameter lifetimes.

## Circle (from the proposal)

```cpp
using F2 = void/(a, b where a : b)(int^/a x, int^/b y) safe;
```

## -fsafe-cxx version (accepts)

```cpp
// Circle 41: an outlives-constraint between two parameter lifetimes, /(a, b where a : b).
// We have no lifetime parameters; the closest type drops the constraint.
using F2 = void(int &x, int &y);

F2 f;
void f(int &x, int &y) { x += y; }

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
@@ -1 +1,12 @@
-using F2 = void/(a, b where a : b)(int^/a x, int^/b y) safe;
\ No newline at end of file
+// Circle 41: an outlives-constraint between two parameter lifetimes, /(a, b where a : b).
+// We have no lifetime parameters; the closest type drops the constraint.
+using F2 = void(int &x, int &y);
+
+F2 f;
+void f(int &x, int &y) { x += y; }
+
+int main() {
+  int x = 1;
+  int y = 2;
+  f(x, y);
+}
```
