# 13a. 5 C++ is too irregular for Profiles

From Sean Baxter's [Why Safety Profiles Failed](https://www.circle-lang.org/draft-profiles.html); the reference verdict is the one the paper says a sound checker must give.

| | Baxter's verdict | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | rejects |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** we reject safe code.

Analog: m.find(1) then it->second is safe; refused by our map-iterator ban (style cost, rewrite with contains/at), not by lifetime.

**Accepted rewrite:** [ours-rewrite.cpp](ours-rewrite.cpp). m.contains(1) and m.at(1) replace find() and the iterator, so no map iterator is used. Safe Rust, on the original shape: accepts.

## Original

```cpp
// Aliasing: the `key` parameter may alias `*this`.
// Lifetimes: the returned T& is only constrained by `*this` and not by `key`.
T& map<Key, T>::at( const Key& key );
T& map<Key, T>::operator[]( const Key& key );

// Aliasing: the `key` parameter may alias `*this`.
// Lifetimes: the returned iterator is only constrained by `*this` and not by
//   `value`.
iterator map<Key, T>::find( const Key& key );
iterator map<Key, T>::lower_bound( const Key& key );
iterator map<Key, T>::upper_bound( const Key& key );

// Aliasing: the `value` parameter may alias `*this`.
// Lifetimes: the returned iterator is only constrained by `*this` and not by
//   `value`.
std::pair<iterator, bool> map<Key, T>::insert( const value_type& value );

// Unsafe!
// Precondition 1: `pos` must point into `*this`
// Aliasing: the `value` parameter may alias `*this` or `pos`
// Lifetimes: The returned iterator is only constrained by `*this` and not by
//   `value`.
iterator map<Key, T>::insert( iterator pos, const value_type& value );

// Aliasing: The `k` and `obj` parameters may alias `*this`.
// Lifetimes: The returned iterator is only constrained by `*this` and not by 
//   `k` or `value`.
template< class M >
std::pair<iterator, bool> map<Key, T>::insert_or_assign( const Key& k, M&& obj )

// Unsafe!
// Precondition 1: `hint` must point into `*this`
// Aliasing: The `k` and `obj` parameters may alias `*this` and `hint`.
// Lifetimes: The returned iterator is only constrained by `*this` and not by
//   `k` or `value`.
template< class M >
iterator insert_or_assign( const_iterator hint, const Key& k, M&& obj );
```

## Variant ours-rewrite.cpp (accepts)

```cpp
// Baxter 13 analog, rewritten: contains() and at() instead of find() and an iterator.
#include <map>
int main() {
  std::map<int, int> m;
  m[1] = 2;
  return m.contains(1) ? m.at(1) : 0;
}
```

## -fsafe-cxx version (rejects)

```cpp
// Baxter 13 analog: map::find result is bound to *this, not to the temporary key.
#include <map>
int main() {
  std::map<int, int> m;
  m[1] = 2;
  auto it = m.find(1);
  return it != m.end() ? it->second : 0;
}
```

Compiler output:

```text
ours.cpp:7:28: error: using a map, set, list or deque iterator directly is not allowed in Safe C++; its bounds are not checked; use at(), contains(), a range-for loop or a standard algorithm
    7 |   return it != m.end() ? it->second : 0;
      |                            ^
1 error generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,37 +1,8 @@
-// Aliasing: the `key` parameter may alias `*this`.
-// Lifetimes: the returned T& is only constrained by `*this` and not by `key`.
-T& map<Key, T>::at( const Key& key );
-T& map<Key, T>::operator[]( const Key& key );
-
-// Aliasing: the `key` parameter may alias `*this`.
-// Lifetimes: the returned iterator is only constrained by `*this` and not by
-//   `value`.
-iterator map<Key, T>::find( const Key& key );
-iterator map<Key, T>::lower_bound( const Key& key );
-iterator map<Key, T>::upper_bound( const Key& key );
-
-// Aliasing: the `value` parameter may alias `*this`.
-// Lifetimes: the returned iterator is only constrained by `*this` and not by
-//   `value`.
-std::pair<iterator, bool> map<Key, T>::insert( const value_type& value );
-
-// Unsafe!
-// Precondition 1: `pos` must point into `*this`
-// Aliasing: the `value` parameter may alias `*this` or `pos`
-// Lifetimes: The returned iterator is only constrained by `*this` and not by
-//   `value`.
-iterator map<Key, T>::insert( iterator pos, const value_type& value );
-
-// Aliasing: The `k` and `obj` parameters may alias `*this`.
-// Lifetimes: The returned iterator is only constrained by `*this` and not by 
-//   `k` or `value`.
-template< class M >
-std::pair<iterator, bool> map<Key, T>::insert_or_assign( const Key& k, M&& obj )
-
-// Unsafe!
-// Precondition 1: `hint` must point into `*this`
-// Aliasing: The `k` and `obj` parameters may alias `*this` and `hint`.
-// Lifetimes: The returned iterator is only constrained by `*this` and not by
-//   `k` or `value`.
-template< class M >
-iterator insert_or_assign( const_iterator hint, const Key& k, M&& obj );
\ No newline at end of file
+// Baxter 13 analog: map::find result is bound to *this, not to the temporary key.
+#include <map>
+int main() {
+  std::map<int, int> m;
+  m[1] = 2;
+  auto it = m.find(1);
+  return it != m.end() ? it->second : 0;
+}
```
