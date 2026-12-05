# 08. 2.3 Inferring safeness

From Sean Baxter's [Why Safety Profiles Failed](https://www.circle-lang.org/draft-profiles.html); the reference verdict is the one the paper says a sound checker must give.

| | Baxter's verdict | -fsafe-cxx |
|---|---|---|
| Verdict | n/a | n/a |

**Result:** not a program.

Declaration of std::sort only; its calls are tested in 09 and 11.

## Original

```cpp
template< class RandomIt >
void sort( RandomIt first, RandomIt last );
```
