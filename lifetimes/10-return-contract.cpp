// A contract naming one source (Rust: fn value_of<'a>(record: &'a str, key: &str) -> &'a str).
// Without it, the result would borrow from both parameters.
#include <string>
#include <string_view>

[[clang::lifetimes(return = record)]]
std::string_view value_of(const std::string& record, const std::string& key) {
  std::string_view r(record);
  return r.substr(r.find(key) + key.size());
}

[[clang::lifetimes(return = record)]]
std::string_view wrong(const std::string& record, const std::string& key) {
  return std::string_view(key);  // ERROR: the contract says the result borrows record only
}

int main() {
  std::string rec = "name=ada";
  std::string_view v = value_of(rec, std::string("name="));  // fine: only rec must outlive v
  return v.size();
}
