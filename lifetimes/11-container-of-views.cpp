// A container of views borrows everything its elements borrow.
#include <string>
#include <string_view>
#include <vector>

int main() {
  std::vector<std::string_view> words;
  {
    std::string line = "a b c";
    words.push_back(line);  // ERROR: words is used (below) after line dies
  }
  return words.size() + words[0].size();  // the use
}
