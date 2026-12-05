// Baxter 05, r4: f4 result outlives the temporary key; safe.
// (Paper writes int& r4, which does not compile against const int&; const added.)
#include <map>
static const int& f4(std::map<int, int>& map, const int& key) {
  return map[key];
}
int main() {
  std::map<int, int> map;
  const int& r4 = f4(map, 40);
  int x = r4;
  return x;
}
