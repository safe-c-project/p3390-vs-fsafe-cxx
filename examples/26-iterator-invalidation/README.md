# 26. 2.2.2 Iterator invalidation

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)).

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | declaration | rejects |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** expressed differently, we reject safe code.

vector implements make_iter: a const iterator, a mutable iterator and a consuming iterator that takes the elements. In C++ these are begin()/end() overloads and an && member; the iterator overloads are accepted, but the consuming loop is refused because std::move of our own range class counts as passing it to a library function.

## Original

```cpp
interface iterator {
  typename item_type;
  optional<item_type> next(self^) safe;
};

interface make_iter {
  typename iter_type;
  typename iter_mut_type;
  typename into_iter_type;

  iter_type      iter(const self^) safe;
  iter_mut_type  iter(self^) safe;
  into_iter_type iter(self) safe;
};

template<class T>
class slice_iterator/(a);

template<class T>
impl vector<T> : make_iter {
  using iter_type = slice_iterator<T const>;
  using iter_mut_type = slice_iterator<T>;
  using into_iter_type  = into_iterator<T>;

  iter_type iter(self const^) noexcept safe override {
    return slice_iterator<const T>(self.slice());
  }

  iter_mut_type iter(self^) noexcept safe override {
    return slice_iterator<T>(self.slice());
  }

  into_iter_type iter(self) noexcept safe override {
    auto p = self^.data();
    auto len = self.size();
    forget(rel self);
    unsafe { return into_iter_type(p, p + len); }
  }
};
```

## -fsafe-cxx version (rejects)

```cpp
// Circle 26: vector implements the make_iter interface: a const iterator, a mutable iterator and a
// consuming iterator that takes the elements and ends the vector. C++ has no interface/impl;
// range-for uses begin()/end(), and the closest consuming form is iterating a moved-out vector.
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

template <class T> class vector {
  std::vector<T> v_{};

public:
  void push_back(T t) { v_.push_back(std::move(t)); }

  // iter(const self^)
  auto begin() const { return v_.begin(); }
  auto end() const { return v_.end(); }

  // iter(self^)
  auto begin() { return v_.begin(); }
  auto end() { return v_.end(); }

  // iter(self): hand over the elements; the moved-from vector stays valid but empty.
  std::vector<T> into_iter() && { return std::move(v_); }
};

int main() {
  vector<std::string> vec;
  vec.push_back("a");
  vec.push_back("b");
  for (std::string &s : vec) s += "!";
  const vector<std::string> &cvec = vec;
  for (const std::string &s : cvec) std::puts(s.c_str());
  for (std::string s : std::move(vec).into_iter()) std::puts(s.c_str());
}
```

Compiler output:

```text
ours.cpp:34:34: error: passing a range of our own class to a library function is not allowed in Safe C++; pass the container member it ranges over
   34 |   for (std::string s : std::move(vec).into_iter()) std::puts(s.c_str());
      |                                  ^
1 error generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,39 +1,35 @@
-interface iterator {
-  typename item_type;
-  optional<item_type> next(self^) safe;
-};
+// Circle 26: vector implements the make_iter interface: a const iterator, a mutable iterator and a
+// consuming iterator that takes the elements and ends the vector. C++ has no interface/impl;
+// range-for uses begin()/end(), and the closest consuming form is iterating a moved-out vector.
+#include <cstdio>
+#include <string>
+#include <utility>
+#include <vector>
 
-interface make_iter {
-  typename iter_type;
-  typename iter_mut_type;
-  typename into_iter_type;
+template <class T> class vector {
+  std::vector<T> v_{};
 
-  iter_type      iter(const self^) safe;
-  iter_mut_type  iter(self^) safe;
-  into_iter_type iter(self) safe;
-};
+public:
+  void push_back(T t) { v_.push_back(std::move(t)); }
 
-template<class T>
-class slice_iterator/(a);
+  // iter(const self^)
+  auto begin() const { return v_.begin(); }
+  auto end() const { return v_.end(); }
 
-template<class T>
-impl vector<T> : make_iter {
-  using iter_type = slice_iterator<T const>;
-  using iter_mut_type = slice_iterator<T>;
-  using into_iter_type  = into_iterator<T>;
+  // iter(self^)
+  auto begin() { return v_.begin(); }
+  auto end() { return v_.end(); }
 
-  iter_type iter(self const^) noexcept safe override {
-    return slice_iterator<const T>(self.slice());
-  }
+  // iter(self): hand over the elements; the moved-from vector stays valid but empty.
+  std::vector<T> into_iter() && { return std::move(v_); }
+};
 
-  iter_mut_type iter(self^) noexcept safe override {
-    return slice_iterator<T>(self.slice());
-  }
-
-  into_iter_type iter(self) noexcept safe override {
-    auto p = self^.data();
-    auto len = self.size();
-    forget(rel self);
-    unsafe { return into_iter_type(p, p + len); }
-  }
-};
\ No newline at end of file
+int main() {
+  vector<std::string> vec;
+  vec.push_back("a");
+  vec.push_back("b");
+  for (std::string &s : vec) s += "!";
+  const vector<std::string> &cvec = vec;
+  for (const std::string &s : cvec) std::puts(s.c_str());
+  for (std::string s : std::move(vec).into_iter()) std::puts(s.c_str());
+}
```
