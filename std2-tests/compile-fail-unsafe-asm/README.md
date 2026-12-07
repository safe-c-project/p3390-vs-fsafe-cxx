# compile-fail/unsafe/asm. compile-fail/unsafe

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | rejects | rejects |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** same verdict.

Inline asm; x86 rdtsc replaced by arm64 mrs cntvct_el0 for this host.

## Original

```cpp
#feature on safety

int main() safe {

  // It's unsafe to use inline ASM. The compiler isn't smart enough 
  // to know that it's not unsound.
  volatile size_t timestamp = 0;
  asm("rdtsc\n"          
      "shl $32, %%rdx\n" 
      "or %%rdx, %q0"    
      :  "=a" (timestamp)
      :: "rdx"
  );
}
```

## -fsafe-cxx version (rejects)

```cpp
// Port of compile-fail/unsafe/asm: inline asm reading the cycle counter. The x86 rdtsc block is
// replaced by the arm64 equivalent (this host is arm64).
#include <cstddef>
int main() {
  volatile std::size_t timestamp = 0;
  std::size_t t;
  asm volatile("mrs %0, cntvct_el0" : "=r"(t));
  timestamp = t;
}
```

Compiler output:

```text
error: inline assembly is not allowed in Safe C++; move it into an unchecked function
1 error generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,14 +1,9 @@
-#feature on safety
-
-int main() safe {
-
-  // It's unsafe to use inline ASM. The compiler isn't smart enough 
-  // to know that it's not unsound.
-  volatile size_t timestamp = 0;
-  asm("rdtsc\n"          
-      "shl $32, %%rdx\n" 
-      "or %%rdx, %q0"    
-      :  "=a" (timestamp)
-      :: "rdx"
-  );
-}
\ No newline at end of file
+// Port of compile-fail/unsafe/asm: inline asm reading the cycle counter. The x86 rdtsc block is
+// replaced by the arm64 equivalent (this host is arm64).
+#include <cstddef>
+int main() {
+  volatile std::size_t timestamp = 0;
+  std::size_t t;
+  asm volatile("mrs %0, cntvct_el0" : "=r"(t));
+  timestamp = t;
+}
```
