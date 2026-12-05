// Baxter 04, f4: result bound only to map, not key.
#include <map>
const int& f4(std::map<int, int>& map, const int& key) {
  return map[key];
}
