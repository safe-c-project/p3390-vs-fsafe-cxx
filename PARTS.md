# What -fsafe-cxx is made of

`-fsafe-cxx` is a mode of a Clang fork. Most of its parts come from upstream LLVM; what it adds is mostly rules that
turn existing analyses and run-time checks into requirements, plus a list of what C++ it refuses.

```mermaid
flowchart LR
  subgraph UP["Upstream LLVM"]
    direction TB
    LS["Clang lifetime safety analysis<br/>(Google): loans, origins, dataflow"]
    AT["Lifetime attributes<br/>lifetimebound, gsl::Owner, gsl::Pointer"]
    SP["Proposed upstream, built here:<br/>lifetime_params, lifetime, lifetimes"]
    AN["API notes<br/>annotate a header without editing it"]
    LC["libc++ hardening (Apple, Google)<br/>bounds checks, bounded iterators"]
    UB["UBSan trap mode<br/>overflow, divide by zero, shift, null, enum, bool"]
    CG["Code generation hardening<br/>zero-init locals, stack clash probes, CET, PAC/BTI"]
  end
  subgraph AP["Apple's Clang"]
    FB["-fbounds-safety"]
  end
  subgraph OURS["Added by -fsafe-cxx"]
    direction TB
    subgraph CT["Checked at compile time"]
      direction TB
      ST["Strict mode<br/>a borrow not proven safe is an error"]
      BR["Borrow rules<br/>invalidation, overlap, elision + body checks,<br/>contract inference, use after move,<br/>null and error checks before *p"]
      LT["Lifetime attributes enforced<br/>stored borrows, containers of views"]
      TH["Thread rules<br/>owned thread arguments, shared_ptr&lt;const T&gt;,<br/>atomics, monitor classes"]
    end
    subgraph RF["Refused, with what to write instead"]
      direction TB
      BL["Language<br/>new, delete, casts, pointer arithmetic, &x,<br/>unions, mutable, mutable globals, varargs, coroutines"]
      BF["Library calls<br/>construct_at, destroy, launder, addressof,<br/>uninitialized_*, raw pointers to C functions,<br/>std::exit, setenv, POSIX pointer I/O"]
    end
    subgraph LB["Library and trusted code"]
      direction TB
      SN["Standard library annotations<br/>safecxx-std.apinotes"]
      SH["safe:: headers<br/>fd, net, result, synchronized, guarded, parse"]
      ES["Escape hatches<br/>__unsafe function or block, trusted classes"]
    end
    subgraph RT["Run time and linking"]
      direction TB
      LK["Always on, locked<br/>a source file cannot turn hardening off"]
      LN["Link check<br/>no linking to code built under other contracts"]
    end
  end
  FSC(["clang++ -fsafe-cxx"])
  SC(["Safe C, the C mode"])
  subgraph EV["Evidence"]
    direction TB
    LE["Lean model of the borrow rules"]
    BA["Blind attack rounds,<br/>API generator (about 4,800 programs)"]
    PT["Ports: json11, argparse,<br/>yaml-cpp, RE2, LevelDB"]
  end

  LS --> ST
  AT --> LT
  SP --> LT
  AN --> SN
  LC --> LK
  UB --> LK
  CG --> LK
  FB --> SC
  CT --> FSC
  RF --> FSC
  LB --> FSC
  RT --> FSC
  FSC --> EV

  classDef up fill:#3b82c4,color:#fff,stroke:#3b82c4
  classDef ap fill:#6b6b6b,color:#fff,stroke:#6b6b6b
  classDef ours fill:#2e9e5b,color:#fff,stroke:#2e9e5b
  classDef ev fill:#8a5cc2,color:#fff,stroke:#8a5cc2
  classDef out fill:#1f2933,color:#fff,stroke:#1f2933
  class LS,AT,SP,AN,LC,UB,CG up
  class FB ap
  class ST,BR,LT,TH,BL,BF,SN,SH,ES,LK,LN ours
  class LE,BA,PT ev
  class FSC,SC out
  style UP fill:#f6f8fa,stroke:#d0d7de
  style AP fill:#f6f8fa,stroke:#d0d7de
  style OURS fill:#f6f8fa,stroke:#d0d7de
  style CT fill:#ffffff,stroke:#d0d7de
  style RF fill:#ffffff,stroke:#d0d7de
  style LB fill:#ffffff,stroke:#d0d7de
  style RT fill:#ffffff,stroke:#d0d7de
  style EV fill:#f6f8fa,stroke:#d0d7de
```

## The parts

| Part | From | What -fsafe-cxx does with it |
|---|---|---|
| Lifetime safety analysis | upstream Clang (Google) | runs it in a strict mode: an unproven borrow is an error, not a missing warning; adds invalidation, the overlap rule and thread rules ([lifetimes](LIFETIMES.md)) |
| `lifetimebound`, `gsl::Owner`, `gsl::Pointer` | upstream Clang | trusted at calls, checked against bodies |
| `lifetime_params`, `lifetime`, `lifetimes` | upstream strawman (not yet in LLVM) | built and enforced here with the same spellings ([part 2](LIFETIMES.md#2-written-lifetimes-for-types-that-store-borrows)) |
| API notes | upstream Clang | carries the standard library's annotations (`safecxx-std.apinotes`) and lets a library be annotated without editing its headers |
| libc++ hardening, bounded iterators | upstream libc++ (Apple, Google) | always on, predefined by the compiler and locked so a source file cannot turn it off |
| UBSan trap mode | upstream Clang | always on for signed overflow, division by zero, shifts, null, out-of-range enum and bool |
| Zero-initialized locals, stack clash probes, CET, PAC/BTI | upstream Clang | always on |
| `-fbounds-safety` | Apple's Clang | used by Safe C (the C mode) for bounds; Safe C++ gets bounds from libc++ instead |
| Refused language features and library calls | `-fsafe-cxx` | each error names what to write instead |
| `safe::` headers | `-fsafe-cxx` | checked wrappers for what the standard library cannot offer safely: file descriptors, sockets, errors, shared state |
| `__unsafe`, trusted classes | `-fsafe-cxx` | the code that is trusted, not checked, and must keep the contracts its declarations state |
| Link check | `-fsafe-cxx` | a checked file cannot link to a body compiled under different contracts or class layouts |
| Lean model, blind rounds, API generator, ports | `-fsafe-cxx` | the evidence: what was proved, attacked and ported |
