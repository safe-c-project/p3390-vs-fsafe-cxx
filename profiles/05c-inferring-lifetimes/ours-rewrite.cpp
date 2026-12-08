// Baxter 05, r6, rewritten: the map lives in main and is passed to f6 instead of being a function-local static.
#include <map>
static const int& f6(std::map<int, int>& map, const int& key) {
  return map[key];
}
int main() {
  std::map<int, int> map;
  const int& r6 = f6(map, 60);
  int z = r6;
  return z;
}
