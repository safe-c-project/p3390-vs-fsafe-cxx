# compile-fail/thread3. compile-fail

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | rejects | n/a |

**Result:** no -fsafe-cxx form.

Not-send callable as a thread entry; C++ has no send trait.

**What Circle can say that -fsafe-cxx cannot:** Not-send callable as a thread entry; C++ has no send trait.

## Original

```cpp
// Copyright 2024 Christian Mazakas
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

#feature on safety

#include <std2.h>

struct [[unsafe::send(false)]] not_send {
  int x_;

  not_send() safe
    : x_{0}
  {}

  int operator()(self const^, int x) safe {
    return x + 1;
  }
};

int main() safe
{
  std2::thread t(not_send{}, 42);
}
```
