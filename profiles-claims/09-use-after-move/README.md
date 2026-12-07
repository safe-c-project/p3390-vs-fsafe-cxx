# Claim program 09-use-after-move

Backs a row of [Claims in Why Safety Profiles Failed](../../README.md#claims-in-why-safety-profiles-failed); paper section 5 C++ is too irregular for Profiles.

A moved-from local may not be used until assigned. There is no relocation: the moved-from object still exists and is destroyed.

## -fsafe-cxx version (rejects)

```cpp
// Paper 5: Rust passes by value with relocation. Here std::move leaves a moved-from object that may not be used.
#include <string>
#include <utility>
void take(std::string s);
std::size_t f() {
  std::string s = "hello";
  take(std::move(s));
  return s.size();
}
```

Compiler output:

```text
ours.cpp:8:10: error: 's' is used after it was moved from; assign it a new value first
    8 |   return s.size();
      |          ^
ours.cpp:7:8: note: moved from here
    7 |   take(std::move(s));
      |        ^
1 error generated.
```
