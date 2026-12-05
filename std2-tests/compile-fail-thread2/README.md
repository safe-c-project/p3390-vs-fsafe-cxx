# compile-fail/thread2. compile-fail

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | rejects | n/a |

**Result:** no -fsafe-cxx form.

Thread entry point is a non-safe function; we have no safe/unsafe function colouring.

**What Circle can say that -fsafe-cxx cannot:** Thread entry point is a non-safe function; we have no safe/unsafe function colouring.

## Original

```cpp
// Copyright 2024 Christian Mazakas
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

#feature on safety

#include <std2.h>

struct not_send {
  int x_;

  not_send() safe
    : x_{0}
  {}
};

void foo(not_send ns)
{}

static_assert(not_send~is_send);

int main() safe
{
  std2::thread t(foo, not_send{});
}
```
