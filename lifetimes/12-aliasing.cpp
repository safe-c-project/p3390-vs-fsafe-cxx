// Aliasing without exclusivity. Two mutable references to one object are allowed; what is checked is the
// thing exclusivity protects against: a change to an owner while something points into it.
#include <string>
#include <variant>
#include <vector>

// Inside a function, aliases are followed to the owner: b.push_back ends x, which borrows v through a.
int local_alias() {
  std::vector<int> v{1};
  std::vector<int>& a = v;  // ERROR: reported at the loan of v: x (through a) is used after b.push_back
  std::vector<int>& b = v;
  int& x = a[0];
  b.push_back(2);
  return x;
}

// Across a call, the callee may assume its mutable arguments do not overlap ...
int callee(std::vector<int>& a, std::vector<int>& b) {
  int& x = a[0];
  b.push_back(2);
  return x;
}
// ... because the caller may not pass overlapping ones (Rust: two &mut to one place).
int caller() {
  std::vector<int> v{1};
  return callee(v, v);  // ERROR
}

// Interior borrows of a variant end when it is assigned.
int variant() {
  std::variant<int, std::string> u = std::string("s");
  std::string& s = std::get<1>(u);  // ERROR: s is used (below) after u = 5
  u = 5;
  return s.size();
}

// Aliased scalars hold no memory that can be freed, so writing through both is safe and allowed.
int scalars() {
  int n = 1;
  int& p = n;
  int& q = n;
  p = 2;
  q = 3;
  return p + q;
}

int main() { return scalars(); }
