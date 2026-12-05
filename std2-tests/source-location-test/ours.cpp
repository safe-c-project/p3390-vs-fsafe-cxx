// Port of source_location_test: print the current file name. Circle calls printf in an unsafe
// block; puts prints the same text without C varargs.
#include <cstdio>
#include <source_location>
void source_location() {
  auto loc = std::source_location::current();
  std::puts(loc.file_name());
}
int main() { source_location(); }
