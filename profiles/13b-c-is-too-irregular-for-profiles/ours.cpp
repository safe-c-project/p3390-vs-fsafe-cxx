// Baxter 13 analog: map::insert(hint, value) with a hint from another map (precondition broken).
#include <map>
int main() {
  std::map<int, int> m1, m2;
  m2[1] = 1;
  m1.insert(m2.begin(), std::pair<const int, int>(2, 3));
  return (int)m1.size();
}
