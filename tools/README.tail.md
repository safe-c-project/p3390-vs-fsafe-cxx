## Run it

Build or download [-fsafe-cxx](https://github.com/safe-c-project/safe-c), then:

```
CXX=/path/to/clang++ bun tools/gen.ts --check
```

This compiles every example and fails if any verdict differs from the one recorded in its `meta.json`. Without
`--check` it regenerates the pages from the compiler's real output. The stock compilers in the safety table are
`STOCK_CLANG` (default `/usr/bin/clang++`), `LIFETIME_CLANG` (default `/opt/homebrew/opt/llvm/bin/clang++`) and `GXX`
(default `g++-16`); a missing one is skipped and its recorded results are kept.

## License

The `circle.cxx` files are code examples from the Safe C++ proposal (P3390) by Sean Baxter and the C++ Alliance
([cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp)), under the Boost Software License 1.0. Everything
else is under the same license.
