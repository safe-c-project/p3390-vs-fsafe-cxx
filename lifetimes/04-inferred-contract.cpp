// A body's real contract replaces the elided one where that is sound.
// Narrowing (the body returns fewer sources than elision assumes) applies to any function:
// lookup returns an element of m, so a temporary key may die while the result lives.
// Widening (the body returns a source elision excludes) applies only to a function no other file
// or earlier caller can see: `static`, first declared at its definition, not recursive, not a template.
#include <map>
#include <string>
#include <vector>

const int& lookup(const std::map<std::string, int>& m, const std::string& key) {
  return m.at(key);
}

// Elision says: a const std::string& result borrows from the std::string parameters only (fallback).
// The body returns an element of names, so the contract becomes {fallback, names}.
static const std::string& nth(const std::string& fallback, const std::vector<std::string>& names,
                              std::size_t i) {
  return i < names.size() ? names[i] : fallback;
}

// The same body in a function other files can call is refused: their callers assume elision.
const std::string& nth_public(const std::string& fallback, const std::vector<std::string>& names,  // ERROR
                              std::size_t i) {
  return i < names.size() ? names[i] : fallback;
}

int main() {
  std::map<std::string, int> m;
  m.emplace(std::string("a"), 1);
  const int& v = lookup(m, std::string("a"));  // fine: borrows m only
  std::vector<std::string> names{std::string("ada")};
  std::string none = "none";
  const std::string& n = nth(none, names, 0);
  return v + n.size();
}
