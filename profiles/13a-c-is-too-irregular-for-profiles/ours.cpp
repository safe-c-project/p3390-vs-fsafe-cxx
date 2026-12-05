// Baxter 13 analog: map::find result is bound to *this, not to the temporary key.
#include <map>
int main() {
  std::map<int, int> m;
  m[1] = 2;
  auto it = m.find(1);
  return it != m.end() ? it->second : 0;
}
