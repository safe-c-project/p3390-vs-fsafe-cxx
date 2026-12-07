# Claim program 06-caller-outlives-argument

Backs a row of [Claims in Why Safety Profiles Failed](../../README.md#claims-in-why-safety-profiles-failed); paper section 4 Lifetime parameters don't cause soundness bugs.

The result is used after the argument it borrows is gone: refused, with the contract inferred from f's body.

## -fsafe-cxx version (rejects)

```cpp
// Paper 4: the result depends on y, and the caller uses it after y is gone. No annotation: f's contract is inferred from its body.
const int &f(const int &x, const int &y) { return y; }
int g() {
  int x = 1;
  const int &r = f(x, 2); // the temporary 2 dies at the end of this statement
  return r;
}
```

Compiler output:

```text
ours.cpp:5:23: warning: temporary bound to local reference 'r' will be destroyed at the end of the full-expression [-Wdangling]
    5 |   const int &r = f(x, 2); // the temporary 2 dies at the end of this statement
      |                       ^
ours.cpp:5:23: error: temporary object does not live long enough [-Werror,-Wlifetime-safety-use-after-scope]
    5 |   const int &r = f(x, 2); // the temporary 2 dies at the end of this statement
      |                       ^
ours.cpp:5:24: note: temporary object is destroyed here
    5 |   const int &r = f(x, 2); // the temporary 2 dies at the end of this statement
      |                        ^
ours.cpp:6:10: note: later used here
    6 |   return r;
      |          ^
```
