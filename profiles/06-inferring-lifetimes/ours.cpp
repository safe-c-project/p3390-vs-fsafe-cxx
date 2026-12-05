// Baxter 06: the -Wlifetime false positive; f4 result does not depend on the key temporary.
#include <map>
#include <utility>
static const int& f4(std::map<int, int>& map, const int& key) {
  return map[key];
}
int main() {
  std::map<int, int> map;
  const int& ref = f4(map, 200);
  int x = ref;
  return x;
}
