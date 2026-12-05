// Baxter 13 analog: insert_or_assign whose key aliases an element of *this (allowed).
#include <map>
int main() {
  std::map<int, int> m;
  m[1] = 2;
  m.insert_or_assign(m.at(1), 5);
  return m.at(2);
}
