# What -fsafe-cxx is made of

`-fsafe-cxx` is a mode of a Clang fork. The analysis engine and the run-time checks come from upstream LLVM; what it
adds is rules that turn them into requirements, and a definition of the C++ it accepts: what is refused outright, and
what is allowed only in a restricted form.

```mermaid
flowchart LR
  subgraph UP["Upstream LLVM"]
    direction TB
    LS["Clang lifetime safety analysis<br/>(Google): loans, origins, dataflow"]
    AT["Lifetime attributes<br/>lifetimebound, gsl::Owner, gsl::Pointer"]
    AN["API notes<br/>annotate a header without editing it"]
    LC["libc++ hardening (Apple, Google)<br/>checked operator[], front, back, *optional,<br/>span, string_view"]
    BI["libc++ bounded iterators<br/>an iterator carries its range"]
    UB["UBSan trap mode<br/>overflow, divide by zero, shift, null, enum, bool"]
    CG["Code generation hardening<br/>zero-init locals, stack clash probes, CET, PAC/BTI"]
  end
  subgraph OURS["Added by -fsafe-cxx"]
    direction TB
    subgraph BD["Bounds"]
      direction TB
      B1["Always on, locked<br/>FAST hardening + bounded iterators in string,<br/>vector, array, optional; #pragma clang final"]
      B2["No unchecked addresses<br/>no pointer arithmetic, &x, C arrays,<br/>indexing a raw pointer, raw data()"]
      B3["Ranges are whole containers<br/>X.begin(), X.end() only, or std::ranges"]
    end
    subgraph BW["Lifetimes and borrows"]
      direction TB
      ST["Strict mode<br/>a borrow not proven safe is an error"]
      BR["Borrow rules<br/>invalidation, overlap, elision + body checks,<br/>contract inference, use after move"]
      LT["Lifetime parameters, built here<br/>lifetime_params, lifetime, lifetimes<br/>(upstream's proposed spelling)"]
      NL["Null and error checks<br/>before *p on unique_ptr, optional, expected"]
    end
    subgraph TH["Threads"]
      direction TB
      T1["Thread arguments own their data<br/>shared state: shared_ptr&lt;const T&gt;,<br/>atomics, monitor classes"]
    end
    subgraph RF["Refused"]
      direction TB
      BL["Language<br/>new, delete, reinterpret_cast, const_cast, C casts,<br/>unions, mutable, mutable globals,<br/>C varargs, coroutines"]
      BF["Library<br/>construct_at, destroy, launder, addressof,<br/>uninitialized_*, allocate, memcpy-style raw pointers,<br/>std::exit, setenv, POSIX pointer I/O"]
    end
    subgraph RS["Allowed only in a restricted form"]
      direction TB
      R1["Borrows in fields: only in view classes<br/>or classes with lifetime parameters"]
      R2["Containers of views: vector, optional,<br/>array, deque, span; elements replaced only<br/>through the container"]
      R3["By-reference lambdas: passed to an algorithm,<br/>or a local that is only called"]
      R4["map, set, list, deque iterators:<br/>range-for and algorithms, not stepped by hand"]
      R5["shared_ptr&lt;T&gt;: changed only by its sole owner;<br/>std::function, std::any: no borrows inside"]
      R6["getenv only in an if; argv read-only;<br/>const tables indexed with a trap;<br/>globals only thread_local numbers"]
    end
    subgraph LB["Library and trusted code"]
      direction TB
      SN["Standard library annotations<br/>safecxx-std.apinotes"]
      SH["safe:: headers<br/>fd, net, result, synchronized, guarded, parse"]
      ES["Trusted code<br/>__unsafe function or block, trusted classes"]
    end
    subgraph LK["Locked and linked"]
      direction TB
      L1["No -w, no diagnostic pragmas,<br/>UB checks and hardening always on"]
      L2["Link check: no linking to code<br/>built under other contracts"]
    end
  end
  FSC(["clang++ -fsafe-cxx"])
  subgraph EV["Evidence"]
    direction TB
    LE["Lean model of the borrow rules"]
    BA["Blind attack rounds,<br/>API generator (about 4,800 programs)"]
    PT["Ports: json11, argparse,<br/>yaml-cpp, RE2, LevelDB"]
  end

  LS --> ST
  AT --> BR
  AN --> SN
  LC --> B1
  BI --> B1
  UB --> L1
  CG --> L1
  BD --> FSC
  BW --> FSC
  TH --> FSC
  RF --> FSC
  RS --> FSC
  LB --> FSC
  LK --> FSC
  FSC --> EV

  classDef up fill:#3b82c4,color:#fff,stroke:#3b82c4
  classDef ours fill:#2e9e5b,color:#fff,stroke:#2e9e5b
  classDef rs fill:#b7791f,color:#fff,stroke:#b7791f
  classDef rf fill:#c0392b,color:#fff,stroke:#c0392b
  classDef ev fill:#8a5cc2,color:#fff,stroke:#8a5cc2
  classDef out fill:#1f2933,color:#fff,stroke:#1f2933
  class LS,AT,AN,LC,BI,UB,CG up
  class B1,B2,B3,ST,BR,LT,NL,T1,SN,SH,ES,L1,L2 ours
  class BL,BF rf
  class R1,R2,R3,R4,R5,R6 rs
  class LE,BA,PT ev
  class FSC out
  style UP fill:#f6f8fa,stroke:#d0d7de
  style OURS fill:#f6f8fa,stroke:#d0d7de
  style BD fill:#ffffff,stroke:#d0d7de
  style BW fill:#ffffff,stroke:#d0d7de
  style TH fill:#ffffff,stroke:#d0d7de
  style RF fill:#ffffff,stroke:#d0d7de
  style RS fill:#ffffff,stroke:#d0d7de
  style LB fill:#ffffff,stroke:#d0d7de
  style LK fill:#ffffff,stroke:#d0d7de
  style EV fill:#f6f8fa,stroke:#d0d7de
```

Blue: upstream LLVM. Green: added by `-fsafe-cxx`. Red: refused. Amber: allowed only in a restricted form.

## How bounds are checked

C++ has no bounds-checked pointer type, so `-fsafe-cxx` removes every way to make an address the library has not
checked, and keeps the library's own checks on:

1. **The library checks every access it hands out.** Every file is built with libc++'s hardening in FAST mode
   (`operator[]`, `front`, `back`, `*optional`, `span` and `string_view` access are checked) and with bounded
   iterators in `std::string`, `std::vector`, `std::array` and `std::optional`, so stepping or dereferencing an
   iterator past its range traps. The compiler predefines these macros and marks them `#pragma clang final`, so a
   source file cannot turn them off.
2. **No other way to make an address.** Pointer arithmetic, `&x`, C arrays, indexing a raw pointer, `data()` and
   `begin()` that return raw pointers, and indexing `unique_ptr<T[]>` are refused. What is left is the library's checked
   accessors.
3. **A range is one container.** An iterator pair must be `X.begin(), X.end()` of one container (or the `std::ranges`
   form that takes the container), so an algorithm cannot be given ends from two different objects.
4. **Iterators the library does not bound are not stepped by hand.** Map, set, list and deque iterators are used only
   through range-for, algorithms, `at()` and `contains()`.

A failed check stops the program at once, like a Rust panic with `panic = "abort"`.

## The parts

| Part | From | What -fsafe-cxx does with it |
|---|---|---|
| Lifetime safety analysis | upstream Clang (Google), [RFC](https://discourse.llvm.org/t/rfc-intra-procedural-lifetime-analysis-in-clang/86291), [docs](https://clang.llvm.org/docs/LifetimeSafety.html) | runs it in a strict mode: an unproven borrow is an error, not a missing warning; adds invalidation, the overlap rule and thread rules ([lifetimes](LIFETIMES.md)) |
| `lifetimebound`, `gsl::Owner`, `gsl::Pointer` | upstream Clang ([docs](https://clang.llvm.org/docs/AttributeReference.html#lifetimebound)) | trusted at calls, checked against bodies |
| `lifetime_params`, `lifetime`, `lifetimes` | built here; spelling from upstream's proposal, not in any LLVM release ([details](LIFETIMES.md#2-written-lifetimes-for-types-that-store-borrows)) | enforced for stores, bodies and calls |
| API notes | upstream Clang | carries the standard library's annotations (`safecxx-std.apinotes`) and lets a library be annotated without editing its headers |
| libc++ hardening, bounded iterators | upstream libc++ (Apple, Google) | always on and locked ([bounds](#how-bounds-are-checked)) |
| UBSan trap mode | upstream Clang | always on for signed overflow, division by zero, shifts, null, out-of-range enum and bool |
| Zero-initialized locals, stack clash probes, CET, PAC/BTI | upstream Clang | always on |
| Refused language features and library calls | `-fsafe-cxx` | each error names what to write instead |
| Restricted forms | `-fsafe-cxx` | the feature is allowed in the shape the checker can prove and refused otherwise, with the allowed shape in the error |
| `safe::` headers | `-fsafe-cxx` | checked wrappers for what the standard library cannot offer safely: file descriptors, sockets, errors, shared state |
| `__unsafe`, trusted classes | `-fsafe-cxx` | code that is trusted, not checked, and must keep the contracts its declarations state |
| Link check | `-fsafe-cxx` | a checked file cannot link to a body compiled under different contracts or class layouts |
| Lean model, blind rounds, API generator, ports | `-fsafe-cxx` | the evidence: what was proved, attacked and ported |

The full lists of refused and restricted forms, with what to write instead, are in the
[Safe C++ guide](https://github.com/safe-c-project/safe-c/blob/main/safe-c-docs/safe-cxx.md#what-is-refused-and-what-to-write-instead).
