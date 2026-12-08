// Baxter 13 analog, rewritten: contains() and at() instead of find() and an iterator.
#include <map>
int main() {
  std::map<int, int> m;
  m[1] = 2;
  return m.contains(1) ? m.at(1) : 0;
}
