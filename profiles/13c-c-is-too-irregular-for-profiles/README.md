# 13c. 5 C++ is too irregular for Profiles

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

Analog: m.insert_or_assign(m.at(1), 5), key aliasing *this, is safe (map insert keeps references valid); refused by the overlap rule.

**Accepted rewrite:** [ours-rewrite.cpp](ours-rewrite.cpp). the key is copied out of the map before the call, so no argument overlaps the mutable map reference. Safe Rust, on the original shape: n/a.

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
// Baxter 13 analog, rewritten: the key is copied out of the map before the call, so no argument aliases *this.
#include <map>
int main() {
  std::map<int, int> m;
  m[1] = 2;
  int key = m.at(1);
  m.insert_or_assign(key, 5);
  return m.at(2);
}
```

## -fsafe-cxx version (rejects)

```cpp
// Baxter 13 analog: insert_or_assign whose key aliases an element of *this (allowed).
#include <map>
int main() {
  std::map<int, int> m;
  m[1] = 2;
  m.insert_or_assign(m.at(1), 5);
  return m.at(2);
}
```

Compiler output:

```text
ours.cpp:6:22: error: an argument that overlaps a mutable reference argument is not allowed in Safe C++; pass the object once, or copy what the call needs first
    6 |   m.insert_or_assign(m.at(1), 5);
      |                      ^
ours.cpp:6:22: error: this points into 'm', which a later call may move or free before this is used
    6 |   m.insert_or_assign(m.at(1), 5);
      |                      ^
ours.cpp:6:5: note: this call may move or free what 'm' holds
    6 |   m.insert_or_assign(m.at(1), 5);
      |   ~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~
ours.cpp:6:22: note: this is used here; keep an index instead of a reference, iterator or view, or take it again after the call
    6 |   m.insert_or_assign(m.at(1), 5);
      |                      ^~~~~~~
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
+// Baxter 13 analog: insert_or_assign whose key aliases an element of *this (allowed).
+#include <map>
+int main() {
+  std::map<int, int> m;
+  m[1] = 2;
+  m.insert_or_assign(m.at(1), 5);
+  return m.at(2);
+}
```
