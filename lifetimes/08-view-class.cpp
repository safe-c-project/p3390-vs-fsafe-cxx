// A class with one lifetime: [[gsl::Pointer]] (Rust: struct Cursor<'a>).
#include <string>
#include <string_view>

struct [[gsl::Pointer]] Cursor {
  std::string_view rest;
  explicit Cursor(std::string_view s) : rest(s) {}
  char peek() const { return rest.empty() ? '\0' : rest.front(); }
};

int main() {
  std::string text = "abc";
  Cursor c(text);      // ERROR: c is used (below) after text may have moved
  char ch = c.peek();  // fine
  text += "def";       // may reallocate text
  return ch + c.peek();  // the use that makes the borrow above an error
}
