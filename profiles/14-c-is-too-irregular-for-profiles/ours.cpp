// Baxter 14: m[1] result is bound to m, not the temporary 1; safe.
#include <map>
int main() {
  std::map<int, int> m;
  m[1] = 2;
  int& value = m[1];
  value = 2;
}
