// Two lifetimes in one class (Rust: struct Entry<'k, 'v>). Each is tracked on its own.
#include <string>
#include <string_view>

struct [[clang::lifetime_params(key, val)]] Entry {
  [[clang::lifetime(key)]] std::string_view k;
  [[clang::lifetime(val)]] std::string_view v;
  [[clang::lifetimes(key = a, val = b)]]
  Entry(std::string_view a, std::string_view b) : k(a), v(b) {}
  [[clang::lifetimes(return = key)]] std::string_view key() const { return k; }
  [[clang::lifetimes(return = val)]] std::string_view value() const { return v; }
};

int main() {
  std::string name = "name";
  std::string_view k, v;
  {
    std::string val = "a value long enough to live on the heap";
    Entry e(name, val);  // ERROR: the val half is used (below) after val dies
    k = e.key();
    v = e.value();
  }
  return k.size()     // fine: name is alive
       + v.size();    // the use: val is gone
}
