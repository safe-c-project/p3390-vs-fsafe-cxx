// Baxter 05, r6: f6 result refers to a static map, not the temporary key; safe.
#include <map>
const int& f6(const int& key) {
  static std::map<int, int> map;
  return map[key];
}
int main() {
  const int& r6 = f6(60);
  int z = r6;
  return z;
}
