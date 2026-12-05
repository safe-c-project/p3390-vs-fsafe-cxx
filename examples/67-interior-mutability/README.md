# 67. 2.6 Interior mutability

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.6 Interior mutability.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | declaration | rejects |

**Result:** no -fsafe-cxx form.

std2::mutex<T> owns T and a lock; lock() returns a guard whose borrow() hands out T^ that cannot outlive the guard, and the guard unlocks in its destructor. The closest C++ is refused several ways: a class nested in a monitor, a reference field in the guard, a monitor method returning a borrow. A generic MutexProtected<T> that passes the data to a callback under the lock is accepted, and a borrow leaking out of the callback is refused (example T1).

**What Circle can say that -fsafe-cxx cannot:** A guard object that lends out the data for exactly as long as the lock is held. A generic mutex<T> does work, but it hands the data to a callback instead (see example T1).

## Circle (from the proposal)

```cpp
template<class T+>
class
[[unsafe::send(T~is_send), unsafe::sync(T~is_send)]]
mutex
{
  using mutex_type = unsafe_cell<std::mutex>;

  unsafe_cell<T> data_;
  box<mutex_type> mtx_;

public:
  class lock_guard/(a)
  {
    friend class mutex;
    mutex const^/a m_;

    lock_guard(mutex const^/a m) noexcept safe
      : m_(m) { }

    public:
    ~lock_guard() safe {
      unsafe { mut m_->mtx_->get()->unlock(); }
    }

    T^ borrow(self^) noexcept safe {
      unsafe { return ^*self->m_->data_.get(); }
    }

    ...
  };

  explicit mutex(T data) noexcept safe
    : data_(rel data)
    , unsafe mtx_(box<mutex_type>::make()) { }

  mutex(mutex const^) = delete;

  lock_guard lock(self const^) safe {
    unsafe { mut self->mtx_->get()->lock();}
    return lock_guard(self);
  }
};
```

## -fsafe-cxx version (rejects)

```cpp
// Circle 67: std2::mutex<T> owns T and a lock; lock() returns a guard whose borrow() hands out T^,
// and the guard unlocks in its destructor. Closest C++: the same shape with a reference in the guard.
#include <cstdio>
#include <mutex>
#include <string>
#include <utility>

template <class T> class mutex {
  T data_;
  std::mutex mtx_;

public:
  class lock_guard {
    friend class mutex;
    mutex &m_;

    explicit lock_guard(mutex &m) noexcept : m_(m) {}

  public:
    ~lock_guard() { m_.mtx_.unlock(); }

    T &borrow() noexcept { return m_.data_; }
  };

  explicit mutex(T data) noexcept : data_(std::move(data)) {}

  mutex(const mutex &) = delete;

  // C++ has no interior mutability, so lock() cannot take *this as const.
  lock_guard lock() {
    mtx_.lock();
    return lock_guard(*this);
  }
};

int main() {
  mutex<std::string> m(std::string("Hello"));
  auto guard = m.lock();
  std::string &s = guard.borrow();
  s.append("!");
  std::puts(s.c_str());
}
```

Compiler output:

```text
ours.cpp:13:9: error: a class nested in a monitor is not allowed in Safe C++; it reaches the fields without the lock; declare it outside
   13 |   class lock_guard {
      |         ^
ours.cpp:37:22: note: in instantiation of template class 'mutex<std::string>' requested here
   37 |   mutex<std::string> m(std::string("Hello"));
      |                      ^
ours.cpp:15:12: error: a field holding a raw pointer, reference or view is not allowed in Safe C++; store an owning type (std::string, std::vector, std::unique_ptr, std::shared_ptr) or an index
   15 |     mutex &m_;
      |            ^
ours.cpp:38:18: note: in instantiation of member class 'mutex<std::string>::lock_guard' requested here
   38 |   auto guard = m.lock();
      |                  ^
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,42 +1,42 @@
-template<class T+>
-class
-[[unsafe::send(T~is_send), unsafe::sync(T~is_send)]]
-mutex
-{
-  using mutex_type = unsafe_cell<std::mutex>;
+// Circle 67: std2::mutex<T> owns T and a lock; lock() returns a guard whose borrow() hands out T^,
+// and the guard unlocks in its destructor. Closest C++: the same shape with a reference in the guard.
+#include <cstdio>
+#include <mutex>
+#include <string>
+#include <utility>
 
-  unsafe_cell<T> data_;
-  box<mutex_type> mtx_;
+template <class T> class mutex {
+  T data_;
+  std::mutex mtx_;
 
 public:
-  class lock_guard/(a)
-  {
+  class lock_guard {
     friend class mutex;
-    mutex const^/a m_;
+    mutex &m_;
 
-    lock_guard(mutex const^/a m) noexcept safe
-      : m_(m) { }
+    explicit lock_guard(mutex &m) noexcept : m_(m) {}
 
-    public:
-    ~lock_guard() safe {
-      unsafe { mut m_->mtx_->get()->unlock(); }
-    }
+  public:
+    ~lock_guard() { m_.mtx_.unlock(); }
 
-    T^ borrow(self^) noexcept safe {
-      unsafe { return ^*self->m_->data_.get(); }
-    }
-
-    ...
+    T &borrow() noexcept { return m_.data_; }
   };
 
-  explicit mutex(T data) noexcept safe
-    : data_(rel data)
-    , unsafe mtx_(box<mutex_type>::make()) { }
+  explicit mutex(T data) noexcept : data_(std::move(data)) {}
 
-  mutex(mutex const^) = delete;
+  mutex(const mutex &) = delete;
 
-  lock_guard lock(self const^) safe {
-    unsafe { mut self->mtx_->get()->lock();}
-    return lock_guard(self);
+  // C++ has no interior mutability, so lock() cannot take *this as const.
+  lock_guard lock() {
+    mtx_.lock();
+    return lock_guard(*this);
   }
-};
\ No newline at end of file
+};
+
+int main() {
+  mutex<std::string> m(std::string("Hello"));
+  auto guard = m.lock();
+  std::string &s = guard.borrow();
+  s.append("!");
+  std::puts(s.c_str());
+}
```
