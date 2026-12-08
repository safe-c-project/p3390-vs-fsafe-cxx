// Baxter 13 analog, rewritten: the key is copied out of the map before the call, so no argument aliases *this.
#include <map>
int main() {
  std::map<int, int> m;
  m[1] = 2;
  int key = m.at(1);
  m.insert_or_assign(key, 5);
  return m.at(2);
}
