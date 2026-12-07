# Claim program 11-span-element-hole

Backs a row of [Claims in Why Safety Profiles Failed](../../README.md#claims-in-why-safety-profiles-failed); paper section 2.2 Inferring lifetimes.

Was a hole, fixed: an element read through a std::span (or iterator) parameter over views now borrows what the element views, so the view cannot outlive its string.

## -fsafe-cxx version (rejects)

```cpp
// Was a hole, now fixed: an element read through a std::span parameter over views borrows what the element views, so r cannot outlive t.
#include <span>
#include <string>
#include <string_view>
#include <vector>
std::string_view first(std::span<const std::string_view> s) { return s[0]; }
int main() {
  std::vector<std::string_view> vs;
  std::string_view r;
  { std::string t(100, 't'); vs.push_back(t); r = first(vs); }
  return r[50];
}
```

Compiler output:

```text
ours.cpp:10:43: error: local variable 't' does not live long enough [-Werror,-Wlifetime-safety-use-after-scope]
   10 |   { std::string t(100, 't'); vs.push_back(t); r = first(vs); }
      |                                           ^
ours.cpp:10:62: note: local variable 't' is destroyed here
   10 |   { std::string t(100, 't'); vs.push_back(t); r = first(vs); }
      |                                                              ^
ours.cpp:11:10: note: later used here
   11 |   return r[50];
      |          ^
1 error generated.
```
