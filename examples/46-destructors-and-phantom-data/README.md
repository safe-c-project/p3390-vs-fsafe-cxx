# 46. 2.2.9 Destructors and phantom data

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.2.9 Destructors and phantom data.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | declaration | rejects |

**Result:** no -fsafe-cxx form.

Vec holds its elements behind T* and declares `T __phantom_data` so the drop check knows its destructor may use T. C++ has no phantom member, and the closest container is refused anyway because a field holding a raw pointer is not allowed.

**What Circle can say that -fsafe-cxx cannot:** Phantom data that tells the drop check what a container's destructor may touch.

## Circle (from the proposal)

```cpp
template<typename T+>
struct Vec {
  ~Vec() safe;

  // Pointer to the data. Since T* has a trivial destructor, template
  // lifetime parameters of T are not used by Vec's dtor.
  T* _data;

  // For the purpose of drop check, declare a member of type T.
  // This is a phantom data member that does not effect data
  // layout or initialization.
  T __phantom_data;
};
```

## -fsafe-cxx version (rejects)

```cpp
// Circle 46: Vec keeps its elements behind T* and declares `T __phantom_data` so the drop check
// knows the destructor may use T. C++ has no phantom member; the closest is the bare container.
#include <cstddef>
#include <memory>

#ifndef __SAFE_CXX__
#define __unsafe
#endif

template <typename T> struct Vec {
  __unsafe ~Vec() { std::allocator<T>().deallocate(_data, 1); }

  // Pointer to the data.
  T *_data = nullptr;
};

int main() { Vec<int> v; }
```

Compiler output:

```text
ours.cpp:14:6: error: a field holding a raw pointer, reference or view is not allowed in Safe C++; store an owning type (std::string, std::vector, std::unique_ptr, std::shared_ptr) or an index
   14 |   T *_data = nullptr;
      |      ^
ours.cpp:17:23: note: in instantiation of template class 'Vec<int>' requested here
   17 | int main() { Vec<int> v; }
      |                       ^
ours.cpp:17:23: error: a variable whose type holds a borrow inside a class is not allowed in Safe C++; keep the reference, view or iterator in a variable of its own
   17 | int main() { Vec<int> v; }
      |                       ^
ours.cpp:17:23: error: a temporary of a class that holds a borrow is not allowed in Safe C++; the checker cannot follow the borrow inside it; pass the reference, view or iterator itself
3 errors generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,13 +1,17 @@
-template<typename T+>
-struct Vec {
-  ~Vec() safe;
+// Circle 46: Vec keeps its elements behind T* and declares `T __phantom_data` so the drop check
+// knows the destructor may use T. C++ has no phantom member; the closest is the bare container.
+#include <cstddef>
+#include <memory>
 
-  // Pointer to the data. Since T* has a trivial destructor, template
-  // lifetime parameters of T are not used by Vec's dtor.
-  T* _data;
+#ifndef __SAFE_CXX__
+#define __unsafe
+#endif
 
-  // For the purpose of drop check, declare a member of type T.
-  // This is a phantom data member that does not effect data
-  // layout or initialization.
-  T __phantom_data;
-};
\ No newline at end of file
+template <typename T> struct Vec {
+  __unsafe ~Vec() { std::allocator<T>().deallocate(_data, 1); }
+
+  // Pointer to the data.
+  T *_data = nullptr;
+};
+
+int main() { Vec<int> v; }
```
