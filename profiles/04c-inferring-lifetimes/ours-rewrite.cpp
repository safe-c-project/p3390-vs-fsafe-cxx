// Baxter 04, f6, rewritten: the map is a parameter instead of a mutable function-local static.
#include <map>
static const int& f6(std::map<int, int>& map, const int& key) {
  return map[key];
}
