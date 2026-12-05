# compile-fail/mutex2. compile-fail

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | rejects | n/a |

**Result:** no -fsafe-cxx form.

Expected error is "cannot convert const int^ to int^": a mutable borrow through a non-mut guard. std::mutex guards no data and C++ has no mut; no analog.

**What Circle can say that -fsafe-cxx cannot:** Expected error is "cannot convert const int^ to int^": a mutable borrow through a non-mut guard. std::mutex guards no data and C++ has no mut; no analog.

## Original

```cpp
// Copyright 2024 Christian Mazakas
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

#feature on safety

#include <std2.h>

int main() safe
{
  std2::mutex<int> mtx = 14;
  int^ x;
  {
    auto guard = mtx.lock();
    x = ^*guard;
  }
}
```
