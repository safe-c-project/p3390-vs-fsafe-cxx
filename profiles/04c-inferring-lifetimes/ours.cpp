// Baxter 04, f6: result bound to a function-local static, not to key.
#include <map>
const int& f6(const int& key) {
  static std::map<int, int> map;
  return map[key];
}
