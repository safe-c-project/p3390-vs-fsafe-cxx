# 69. 2.7 send and sync

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.7 send and sync.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | declaration | rejects |

**Result:** no -fsafe-cxx form.

std2::rc, a non-atomic reference-counted pointer, is declared send(false) so it cannot cross threads. C++ has no send marker and no non-atomic shared owner, and a user-written rc is refused because it needs raw pointer fields.

**What Circle can say that -fsafe-cxx cannot:** A per-type marker that keeps a type from being sent to another thread.

## Circle (from the proposal)

```cpp
template<class T+>
class [[unsafe::send(false)]] rc;
```

## -fsafe-cxx version (rejects)

```cpp
// Circle 69: std2::rc, a non-atomic reference-counted pointer, is declared send(false).
// C++ has no send marker and no non-atomic shared owner; a user-written rc needs raw pointer fields.

template <class T> class rc {
  T *p_ = nullptr;
  long *count_ = nullptr;

public:
  rc() = default;
};

int main() { rc<int> r; }
```

Compiler output:

```text
ours.cpp:5:6: error: a field holding a raw pointer, reference or view is not allowed in Safe C++; store an owning type (std::string, std::vector, std::unique_ptr, std::shared_ptr) or an index
    5 |   T *p_ = nullptr;
      |      ^
ours.cpp:12:22: note: in instantiation of template class 'rc<int>' requested here
   12 | int main() { rc<int> r; }
      |                      ^
ours.cpp:6:9: error: a field holding a raw pointer, reference or view is not allowed in Safe C++; store an owning type (std::string, std::vector, std::unique_ptr, std::shared_ptr) or an index
    6 |   long *count_ = nullptr;
      |         ^
ours.cpp:12:22: error: a variable whose type holds a borrow inside a class is not allowed in Safe C++; keep the reference, view or iterator in a variable of its own
   12 | int main() { rc<int> r; }
      |                      ^
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,2 +1,12 @@
-template<class T+>
-class [[unsafe::send(false)]] rc;
\ No newline at end of file
+// Circle 69: std2::rc, a non-atomic reference-counted pointer, is declared send(false).
+// C++ has no send marker and no non-atomic shared owner; a user-written rc needs raw pointer fields.
+
+template <class T> class rc {
+  T *p_ = nullptr;
+  long *count_ = nullptr;
+
+public:
+  rc() = default;
+};
+
+int main() { rc<int> r; }
```
