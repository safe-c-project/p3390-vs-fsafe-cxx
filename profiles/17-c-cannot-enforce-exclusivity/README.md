# 17. 5.1 C++ cannot enforce exclusivity

From Sean Baxter's [Why Safety Profiles Failed](https://www.circle-lang.org/draft-profiles.html); the reference verdict is the one the paper says a sound checker must give.

| | Baxter's verdict | -fsafe-cxx |
|---|---|---|
| Verdict | n/a | accepts |

**Result:** expressed differently, same verdict.

Circle syntax rule (no implicit mutable binding); its C++ form int& ref = x is safe and accepted.

## Original

```cpp
#feature on safety

int main() safe {
  int x = 1;
  int^ ref = x;  // Ill-formed! Can't bind mutable reference to lvalue.
}
```

## -fsafe-cxx version (accepts)

```cpp
// Baxter 17: Circle refuses an implicit mutable binding to an lvalue; in C++ this is int& ref = x.
int main() {
  int x = 1;
  int& ref = x;
  (void)ref;
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,6 +1,6 @@
-#feature on safety
-
-int main() safe {
+// Baxter 17: Circle refuses an implicit mutable binding to an lvalue; in C++ this is int& ref = x.
+int main() {
   int x = 1;
-  int^ ref = x;  // Ill-formed! Can't bind mutable reference to lvalue.
-}
\ No newline at end of file
+  int& ref = x;
+  (void)ref;
+}
```
