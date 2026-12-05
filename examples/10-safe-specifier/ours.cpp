// Circle 10: `safe` as part of a function type. We have no safe-specifier: every function in a
// -fsafe-cxx file is checked, and __unsafe applies to a function declaration, not to a type.
using F1 = void(int);
using F2 = void(int); // no way to write "void(int) safe"
using F3 = void(int) noexcept;
using F4 = void(int) noexcept; // no way to write "void(int) noexcept safe"

int main() {}
