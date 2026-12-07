# 13b. 5 C++ is too irregular for Profiles

From Sean Baxter's [Why Safety Profiles Failed](https://www.circle-lang.org/draft-profiles.html); the reference verdict is the one the paper says a sound checker must give.

| | Baxter's verdict | -fsafe-cxx |
|---|---|---|
| Verdict | rejects | rejects |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** same verdict.

Analog: m1.insert(m2.begin(), v) breaks the hint precondition; refused.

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

## -fsafe-cxx version (rejects)

```cpp
// Baxter 13 analog: map::insert(hint, value) with a hint from another map (precondition broken).
#include <map>
int main() {
  std::map<int, int> m1, m2;
  m2[1] = 1;
  m1.insert(m2.begin(), std::pair<const int, int>(2, 3));
  return (int)m1.size();
}
```

Compiler output:

```text
ours.cpp:6:13: error: an iterator that may not come from this container is not allowed in Safe C++; take the iterator from the same container, by name, in this call
    6 |   m1.insert(m2.begin(), std::pair<const int, int>(2, 3));
      |             ^
ours.cpp:6:13: error: passing a map, set, list or deque iterator is not allowed in Safe C++; its bounds are not checked; erase or look up by key, or use a range-for loop or a std::ranges algorithm on the container
ours.cpp:6:13: error: passing a map, set, list or deque iterator is not allowed in Safe C++; its bounds are not checked; erase or look up by key, or use a range-for loop or a std::ranges algorithm on the container
3 errors generated.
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
+// Baxter 13 analog: map::insert(hint, value) with a hint from another map (precondition broken).
+#include <map>
+int main() {
+  std::map<int, int> m1, m2;
+  m2[1] = 1;
+  m1.insert(m2.begin(), std::pair<const int, int>(2, 3));
+  return (int)m1.size();
+}
```
