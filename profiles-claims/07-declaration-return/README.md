# Claim program 07-declaration-return

Backs a row of [Claims in Why Safety Profiles Failed](../../README.md#claims-in-why-safety-profiles-failed); paper section 2.2 Inferring lifetimes.

With no body and no annotation the result borrows every argument, the Profiles convention, so a safe call is refused. [[clang::lifetimebound]] on the right parameter fixes it.

## Variant ours-lifetimebound.cpp (accepts)

```cpp
// [[clang::lifetimebound]] on a says the result borrows only a; it is checked where the body is compiled.
const int &pick(const int &a [[clang::lifetimebound]], const int &b);
int g() {
  int x = 1;
  const int &r = pick(x, 2);
  return r;
}
```

## -fsafe-cxx version (rejects)

```cpp
// Paper 2.2: a declaration-only function returning a reference. With no annotation the result borrows every argument.
const int &pick(const int &a, const int &b);
int g() {
  int x = 1;
  const int &r = pick(x, 2); // 2 is a temporary
  return r;
}
```

Compiler output:

```text
ours.cpp:5:26: error: temporary object does not live long enough [-Werror,-Wlifetime-safety-use-after-scope]
    5 |   const int &r = pick(x, 2); // 2 is a temporary
      |                          ^
ours.cpp:5:27: note: temporary object is destroyed here
    5 |   const int &r = pick(x, 2); // 2 is a temporary
      |                           ^
ours.cpp:6:10: note: later used here
    6 |   return r;
      |          ^
1 error generated.
```
