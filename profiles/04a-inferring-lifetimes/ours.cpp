// Baxter 04, f4: result bound only to map, not key.
#include <map>
static const int& f4(std::map<int, int>& map, const int& key) {
  return map[key];
}
