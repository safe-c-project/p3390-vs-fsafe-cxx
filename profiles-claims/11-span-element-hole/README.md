# Claim program 11-span-element-hole

Backs a row of [Claims in Why Safety Profiles Failed](../../README.md#claims-in-why-safety-profiles-failed); paper section 2.2 Inferring lifetimes.

Known hole, fix in progress: an element read through a std::span (or iterator) parameter over views is tied only to the container, so the view outlives its string. A use after free that -fsafe-cxx accepts.

## -fsafe-cxx version (accepts)

```cpp
// Known hole: an element read through a std::span parameter over views is tied to the vector, not to the string the view points at. Fix in progress.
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
