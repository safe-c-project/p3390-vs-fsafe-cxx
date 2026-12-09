// The body is checked against the elided contract: a method may return only borrows of the object.
#include <string>

struct Config {
  std::string path;
  const std::string& pick(const std::string& fallback) const {
    return path.empty() ? fallback : path;  // ERROR: fallback is not a source under elision
  }
};

int main() { return 0; }
