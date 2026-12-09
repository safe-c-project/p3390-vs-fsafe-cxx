// A method's result borrows from the object (Rust: fn name(&self) -> &str).
#include <string>
#include <string_view>

class Person {
  std::string name_;
public:
  explicit Person(std::string n) : name_(std::move(n)) {}
  std::string_view name() const { return name_; }
};

int main() {
  Person p("ada");
  std::string_view ok = p.name();             // fine: p outlives ok
  std::string_view n = Person("bob").name();  // ERROR: the Person dies at the semicolon
  return ok.size() + n.size();
}
