// Builds README.md for every example and the top-level README from each
// example's meta.json, compiling ours.cpp (and its variants) with -fsafe-cxx to
// record the real verdict and errors. --check only verifies that every
// verdict still matches meta.json and that the generated files are current.
// Each program is also compiled with stock compilers (STOCK_CLANG, default
// /usr/bin/clang++, and GXX, default g++-16; a missing one is skipped), with and
// without their lifetime warnings, and the results are recorded in meta.json.
//
// Usage: CXX=/path/to/clang++ bun tools/gen.ts [--check]
import { readdirSync, readFileSync, writeFileSync, existsSync } from "fs";
import { spawnSync } from "child_process";
import { tmpdir } from "os";
import { join, dirname } from "path";

const CXX = process.env.CXX ?? "clang++";
const check = process.argv.includes("--check");
// The safe:: headers (<safe/synchronized.hpp> ...): the release package has them in share/safe-cxx-std,
// which safec++ passes; a development build is pointed at the repo copy with SAFE_CXX_STD.
const SAFE_STD = process.env.SAFE_CXX_STD ?? join(dirname(CXX), "..", "share", "safe-cxx-std");
const safeStd = existsSync(SAFE_STD) ? ["-isystem", SAFE_STD] : [];
const flags = ["-std=c++23", "-w", "-fno-color-diagnostics", ...safeStd];
if (process.platform === "darwin") {
  const sdk = spawnSync("xcrun", ["--show-sdk-path"]).stdout.toString().trim();
  flags.push("-isysroot", sdk, "-isystem", `${sdk}/usr/include/c++/v1`);
}

type Meta = {
  id: string; section: string; kind: string; circle: string; ours: string;
  our_error: string; explanation: string; lost: string; outcome: string;
  variants?: Record<string, string>;
  // A safe program we refuse (outcome false-positive) has a plain C++ rewrite that
  // we accept and that behaves the same; rust says whether safe Rust refuses the
  // original shape.
  rewrite?: string; rewrite_change?: string; rust?: string;
  stock?: Record<string, string>; profiles_paper?: string;
};

// Stock compilers, as a baseline. No complete Profiles implementation exists, so
// the lifetime warnings of clang and GCC stand in for it. A program is "flagged"
// if it does not compile or gets a warning from one of the memory-safety groups
// below; other warnings (unused variables and the like) do not count.
const STOCK_CLANG = process.env.STOCK_CLANG ?? "/usr/bin/clang++";
// Apple clang 21 accepts -Wlifetime-safety but does not run the analysis, so
// the lifetime stand-in uses an upstream LLVM release that does.
const LIFETIME_CLANG = process.env.LIFETIME_CLANG ?? "/opt/homebrew/opt/llvm/bin/clang++";
const GXX = process.env.GXX ?? "g++-16";
const version = (cxx: string) => {
  const r = spawnSync(cxx, ["--version"]);
  if (r.status !== 0) return "";
  const m = r.stdout.toString().match(/^(Apple clang|Homebrew clang|clang|g\+\+[^)]*\)) version (\d+)|^(g\+\+).*?(\d+)\.\d+\.\d+/m);
  if (!m) return cxx;
  return m[1] ? `${m[1].replace("Homebrew clang", "LLVM clang")} ${m[2]}` : `GCC ${m[4]}`;
};
const stockFlags = (clang: boolean) => ["-std=c++23", "-Wall", "-Wextra", "-D__unsafe=", ...safeStd, clang ? "-fno-color-diagnostics" : "-fdiagnostics-color=never",
  ...(clang && process.platform === "darwin" ? ["-isysroot", spawnSync("xcrun", ["--show-sdk-path"]).stdout.toString().trim()] : [])];
const STOCK: { key: string; label: string; cxx: string; args: string[] }[] = [
  { key: "clang", label: `Standard C++ (${version(STOCK_CLANG)})`, cxx: STOCK_CLANG, args: [...stockFlags(true), "-fsyntax-only"] },
  { key: "gcc", label: `Standard C++ (${version(GXX)})`, cxx: GXX, args: [...stockFlags(false), "-O2", "-c", "-o", "/dev/null"] },
  { key: "clang_lifetime", label: `Profiles stand-in: ${version(LIFETIME_CLANG)} lifetime warnings`, cxx: LIFETIME_CLANG,
    args: [...stockFlags(true), "-fsyntax-only", "-Wdangling", "-Wdangling-gsl", "-Wreturn-stack-address", "-Wlifetime-safety"] },
  // GCC's dangling and use-after-free warnings come from its optimizer, so it has to generate code.
  { key: "gcc_lifetime", label: `Profiles stand-in: ${version(GXX)} dangling warnings`, cxx: GXX,
    args: [...stockFlags(false), "-O2", "-c", "-o", "/dev/null", "-Wdangling-reference", "-Wdangling-pointer=2", "-Wuse-after-free=3"] },
].filter(c => spawnSync(c.cxx, ["--version"]).status === 0);
const MEMORY_WARNING = /\[-W(dangling[\w-]*|return-stack-address|return-local-addr|lifetime-safety[\w-]*|use-after-free[\w=-]*|free-nonheap-object|array-bounds[\w=-]*|stringop-[\w-]+|(maybe-)?uninitialized|mismatched-new-delete|self-move|address-of-temporary)\]/;

async function stockVerdict(c: typeof STOCK[number], dir: string): Promise<string> {
  const p = Bun.spawn([c.cxx, ...c.args, "ours.cpp"], { cwd: dir, stdout: "pipe", stderr: "pipe" });
  const err = await new Response(p.stderr).text();
  if ((await p.exited) !== 0) return "error";
  return MEMORY_WARNING.test(err) ? "warns" : "silent";
}

// Runs every stock compile up front, a few at a time.
async function stockAll(dirs: string[]): Promise<Map<string, Record<string, string>>> {
  const out = new Map<string, Record<string, string>>(dirs.map(d => [d, {}]));
  const jobs = dirs.flatMap(d => STOCK.map(c => async () => { out.get(d)![c.key] = await stockVerdict(c, d); }));
  const width = navigator.hardwareConcurrency || 8;
  await Promise.all(Array.from({ length: width }, async () => { while (jobs.length) await jobs.shift()!(); }));
  // Jobs finish in any order; key order must not change meta.json.
  for (const [d, r] of out) out.set(d, Object.fromEntries(STOCK.map(c => [c.key, r[c.key]])));
  return out;
}

type Source = { dir: string; title: string; short: string; cite: string; theirs: string; min: number };
const SOURCES: Source[] = [
  { dir: "examples", title: "The P3390 proposal", short: "P3390 examples", theirs: "Circle", min: 78,
    cite: "From the Safe C++ proposal, P3390 ([paper](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html))" },
  { dir: "profiles", title: "Why Safety Profiles Failed", short: "Profiles paper examples", theirs: "Baxter's verdict", min: 33,
    cite: "From Sean Baxter's [Why Safety Profiles Failed](https://www.circle-lang.org/draft-profiles.html); the reference verdict is the one the paper says a sound checker must give" },
  { dir: "std2-tests", title: "The std2 test suite", short: "std2 tests", theirs: "Circle", min: 59,
    cite: "From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types" },
];

const OUTCOME: Record<string, string> = {
  "agrees": "same verdict",
  "false-positive": "we reject safe code",
  "stricter": "we reject at compile time what Circle stops at run time",
  "catches-legacy-bug": "we reject a bug Circle compiles unchecked (legacy code)",
  "rewritten": "expressed differently, same verdict",
  "rewritten-differs": "expressed differently, we reject safe code",
  "traps-instead": "we stop at run time what Circle rejects at compile time",
  "unmarked-call": "we accept a call Circle wants marked unsafe (no memory error)",
  "plain-cpp-rejects": "plain C++ already rejects it",
  "cannot-express": "no -fsafe-cxx form",
  "not-code": "not a program",
  "accepts-memory-error": "we accept a memory error",
};

function compile(dir: string, file: string) {
  const r = spawnSync(CXX, [...flags, "-fsafe-cxx", "-fsyntax-only", file], { cwd: dir });
  const out = (r.stdout.toString() + r.stderr.toString()).trim();
  return { verdict: r.status === 0 ? "accepts" : "rejects", out };
}

function runTrap(dir: string, file: string): string {
  const exe = join(tmpdir(), `scc-${process.pid}`);
  const b = spawnSync(CXX, [...flags, "-fsafe-cxx", "-O1", file, "-o", exe], { cwd: dir });
  if (b.status !== 0) return "rejects";
  const r = spawnSync(exe, [], { timeout: 10000 });
  return r.signal || (r.status ?? 0) >= 128 ? "traps" : "accepts";
}

const fence = (lang: string, s: string) => "```" + lang + "\n" + s.trimEnd() + "\n```\n";
const unifiedDiff = (dir: string, a: string, b: string) =>
  spawnSync("diff", ["-u", "--label", a, "--label", b, a, b], { cwd: dir }).stdout.toString();

let failures = 0;
const emit = (path: string, text: string) => {
  if (!check) return writeFileSync(path, text);
  if (!existsSync(path) || readFileSync(path, "utf8") !== text) { failures++; console.log(`STALE ${path}`); }
};

// A rewrite must be accepted by -fsafe-cxx and, built as plain C++, print the same
// stdout and exit with the same code as ours.cpp. A file with no main has nothing
// to run, so it is only compiled.
function checkRewrite(dir: string, m: Meta) {
  const f = m.rewrite!;
  const fail = (why: string) => { failures++; console.log(`FAIL ${dir}: ${why}`); };
  if (!existsSync(join(dir, f))) return fail(`rewrite ${f} is missing`);
  if (!m.rewrite_change || !["refuses", "accepts", "n/a"].includes(m.rust ?? "")) return fail("rewrite_change or rust missing in meta.json");
  const c = compile(dir, f);
  if (c.verdict !== "accepts") return fail(`rewrite ${f} is ${c.verdict}\n${c.out.split("\n").slice(0, 4).join("\n")}`);
  const run = (file: string) => {
    const exe = join(tmpdir(), `scc-rw-${process.pid}`);
    const b = spawnSync(STOCK_CLANG, [...stockFlags(true), "-w", file, "-o", exe], { cwd: dir });
    if (b.status !== 0) return undefined;
    const r = spawnSync(exe, [], { timeout: 30000 });
    return `exit ${r.status ?? r.signal}\n${r.stdout}`;
  };
  const want = run("ours.cpp");
  if (want !== undefined && run(f) !== want) fail(`rewrite ${f} does not print and exit like ours.cpp`);
}

// Compiles ours.cpp and its variants in dir, checks each verdict against the
// recorded one, and returns the page text with code and compiler output.
function programs(dir: string, want: string, variants?: Record<string, string>, plainRejects = false): string {
  let page = "";
  for (const f of readdirSync(dir).filter(f => /^ours(-.*)?\.cpp$/.test(f)).sort()) {
    const c = compile(dir, f);
    let verdict = c.verdict;
    if (f === "ours.cpp") {
      if (want === "traps") verdict = runTrap(dir, f);
      // A rejection only counts if the file is valid C++ without the flag.
      if (c.verdict === "rejects" && !plainRejects &&
          spawnSync(CXX, [...flags, "-D__unsafe=", "-fsyntax-only", f], { cwd: dir }).status !== 0) {
        failures++;
        console.log(`FAIL ${dir}: ours.cpp is not valid C++ without -fsafe-cxx`);
      }
      if (want !== "n/a" && verdict !== want) {
        failures++;
        console.log(`FAIL ${dir}: meta says ${want}, compiler ${verdict}`);
      }
    }
    const wantVariant = variants?.[f];
    if (f !== "ours.cpp" && wantVariant && verdict !== wantVariant) {
      failures++;
      console.log(`FAIL ${dir}: ${f} expected ${wantVariant}, compiler ${verdict}`);
    }
    page += `\n## ${f === "ours.cpp" ? "-fsafe-cxx version" : "Variant " + f} (${verdict})\n\n`;
    page += fence("cpp", readFileSync(join(dir, f), "utf8"));
    if (c.out) page += `\nCompiler output:\n\n` + fence("text", c.out.split("\n").slice(0, 12).join("\n"));
  }
  return page;
}

// Programs both Circle and -fsafe-cxx can express; only these get the stock
// compilers and count in the safety table.
const NOT_PROGRAM = ["not-code", "plain-cpp-rejects", "cannot-express"];
const isProgram = (m: Meta, dir: string) => !NOT_PROGRAM.includes(m.outcome) && existsSync(join(dir, "ours.cpp"));
const metaDirs = SOURCES.flatMap(src => readdirSync(src.dir).sort().map(d => join(src.dir, d)));
const metaOf = new Map(metaDirs.map(dir => [dir, JSON.parse(readFileSync(join(dir, "meta.json"), "utf8")) as Meta]));
const stock = await stockAll(metaDirs.filter(d => isProgram(metaOf.get(d)!, d)));
const STOCK_WORD: Record<string, string> = { error: "does not compile", warns: "warns", silent: "no warning" };

const bySource = new Map<string, Meta[]>();
const folderOf = new Map<Meta, string>();
for (const src of SOURCES) {
  const rows: Meta[] = [];
  bySource.set(src.dir, rows);
  for (const d of readdirSync(src.dir).sort()) {
    const dir = join(src.dir, d);
    const m = metaOf.get(dir)!;
    rows.push(m);
    folderOf.set(m, dir);

    // Stock results are recomputed on every run: written to meta.json, or
    // compared with it under --check.
    const got = stock.get(dir);
    const want = got ? { ...m.stock, ...got } : undefined;
    if (JSON.stringify(want) !== JSON.stringify(m.stock)) {
      if (check) { failures++; console.log(`FAIL ${dir}: stock compilers say ${JSON.stringify(got)}, meta.json ${JSON.stringify(m.stock)}`); }
      else { m.stock = want; if (!want) delete m.stock; writeFileSync(join(dir, "meta.json"), JSON.stringify(m, null, 2) + "\n"); }
    }

    let page = `# ${m.id}. ${m.section}\n\n${src.cite}.\n\n`;
    page += `| | ${src.theirs} | -fsafe-cxx |\n|---|---|---|\n| Verdict | ${m.circle} | ${m.ours} |\n\n`;
    if (m.stock) {
      page += `The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.\n\n| Compiler | Result |\n|---|---|\n`;
      for (const c of STOCK) if (m.stock[c.key]) page += `| ${c.label} | ${STOCK_WORD[m.stock[c.key]]} |\n`;
      if (m.profiles_paper) page += `| Profiles (per the paper) | ${m.profiles_paper} |\n`;
      page += "\n";
    }
    page += `**Result:** ${OUTCOME[m.outcome] ?? m.outcome}.\n\n${m.explanation}\n\n`;
    if (m.lost) page += `**What Circle can say that -fsafe-cxx cannot:** ${m.lost}\n\n`;
    if (m.rewrite) page += `**Accepted rewrite:** [${m.rewrite}](${m.rewrite}). ${m.rewrite_change} Safe Rust, on the original shape: ${m.rust}.\n\n`;
    if (existsSync(join(dir, "circle.cxx")))
      page += `## Original\n\n` + fence("cpp", readFileSync(join(dir, "circle.cxx"), "utf8"));

    page += programs(dir, m.ours, m.variants, m.outcome === "plain-cpp-rejects");
    if (m.rewrite) checkRewrite(dir, m);
    else if (m.outcome === "false-positive") { failures++; console.log(`FAIL ${dir}: false-positive without a rewrite`); }
    if (existsSync(join(dir, "circle.cxx")) && existsSync(join(dir, "ours.cpp")))
      page += `\n## Diff\n\n` + fence("diff", unifiedDiff(dir, "circle.cxx", "ours.cpp"));
    emit(join(dir, "README.md"), page);
  }
  if (rows.length < src.min) { failures++; console.log(`FAIL only ${rows.length} examples in ${src.dir}`); }
}

// The summary counts come from meta.json, so a verdict change shows up here too.
const count = (rows: Meta[], ...os: string[]) => rows.filter(r => os.includes(r.outcome)).length;
const all = SOURCES.flatMap(s => bySource.get(s.dir)!);
const pct = (n: number, d: number) => (d ? Math.round((100 * n) / d) : 0);
const link = (m: Meta) => `[${m.id}](${folderOf.get(m)})`;

let top = readFileSync("tools/README.head.md", "utf8");
const claimsText = readFileSync("tools/claims.md", "utf8");
const verdicts = [...claimsText.matchAll(/^\| [AB]\d+ \|.*\| ([^|]*) \|\s*$/gm)].map(m => m[1].trim());
const vcount = (p: RegExp) => verdicts.filter(v => p.test(v)).length;

// Safety: programs both sides can express. Whether a program has a memory error
// is Circle's verdict (Baxter's, for the Profiles paper): it rejects or traps.
const programs_ = all.filter(m => isProgram(m, folderOf.get(m)!));
// Some outcomes override that: safe code we reject (Circle may reject it too, for
// its own reasons) and a call Circle wants marked unsafe are not memory errors,
// and a bug in legacy code Circle leaves unchecked is one.
const isBad = (m: Meta) => m.outcome === "catches-legacy-bug" ||
  (!["unmarked-call", "false-positive", "rewritten-differs"].includes(m.outcome) && ["rejects", "traps", "panics"].includes(m.circle));
type Seen = "compile" | "run" | "missed" | "accepted" | "rejected";
const fromVerdict = (m: Meta, v: string): Seen =>
  isBad(m) ? (v === "rejects" ? "compile" : v === "traps" || v === "panics" ? "run" : "missed") : (v === "rejects" ? "rejected" : "accepted");
const fromStock = (m: Meta, key: string): Seen | undefined => {
  const v = m.stock?.[key];
  if (!v) return undefined;
  return fromVerdict(m, v === "silent" ? "accepts" : "rejects");
};
const CHECKERS: { label: string; seen: (m: Meta) => Seen | undefined; runs: boolean }[] = [
  ...STOCK.map(c => ({ label: c.label, seen: (m: Meta) => fromStock(m, c.key), runs: false })),
  { label: "Profiles (per the paper; only the examples where it says what Profiles does)", seen: (m: Meta) => m.profiles_paper ? fromVerdict(m, m.profiles_paper) : undefined, runs: false },
  { label: "Circle (its verdict decides which programs are memory errors)", seen: (m: Meta) => fromVerdict(m, m.circle), runs: true },
  { label: "**-fsafe-cxx**", seen: (m: Meta) => fromVerdict(m, m.ours), runs: true },
];
const nBad = programs_.filter(isBad).length;
top += `\n## Safety\n\n${programs_.length} programs that both P3390 and -fsafe-cxx can express: ${nBad} with a memory error and ${programs_.length - nBad} safe.\n\n` +
  `- **What counts as a memory error:** Circle rejects it or stops it at run time (for the Profiles paper, Baxter says so). Also counted: bugs in legacy code that Circle leaves unchecked. Not counted: safe code Circle refuses for other reasons, such as a call not marked unsafe.\n` +
  `- **Stock compilers** get the -fsafe-cxx version, which is plain C++23, with -std=c++23 -Wall -Wextra. Only warnings from a memory-safety group (such as -Wdangling or -Wreturn-stack-address) count. They are not run, so their run-time column is empty.\n` +
  `- **Profiles** has no complete implementation, so clang's and GCC's lifetime warnings stand in for it.\n\n`;
top += `| Checker | Memory errors caught at compile time | Caught at run time | Missed | Safe programs accepted | Safe programs rejected |\n|---|---|---|---|---|---|\n`;
for (const c of CHECKERS) {
  const seen = programs_.map(m => c.seen(m)).filter((s): s is Seen => !!s);
  const n = (s: Seen) => seen.filter(x => x === s).length;
  const bad = n("compile") + n("run") + n("missed"), good = n("accepted") + n("rejected");
  const cell = (s: Seen, d: number) => `${n(s)} of ${d} (${pct(n(s), d)}%)`;
  top += `| ${c.label} | ${cell("compile", bad)} | ${c.runs ? cell("run", bad) : "not run"} | ${cell("missed", bad)} | ${cell("accepted", good)} | ${cell("rejected", good)} |\n`;
}
// Circle checks only `safe` code, so its "missed" cases are legacy C++ it leaves unchecked by design, not holes in
// its checker. Say so under the table, or the row reads as a claim the data does not support.
const legacy = programs_.filter(m => m.outcome === "catches-legacy-bug" && m.circle === "accepts");
if (legacy.length)
  top += `\nCircle's ${legacy.length} missed are all legacy C++ (${legacy.map(link).join(", ")}), which Circle compiles unchecked by design, as Rust does not check \`unsafe\` code. In its \`safe\` code, Circle misses none. -fsafe-cxx checks the whole file, so it rejects them.\n`;
for (const m of programs_)
  if (isBad(m) && m.ours === "accepts") top += `\nMemory error -fsafe-cxx accepts, ${link(m)}: ${m.explanation}\n`;

for (const src of SOURCES) {
  top += `\n## ${src.title}\n\n| # | Section | ${src.theirs} | -fsafe-cxx | Result |\n|---|---|---|---|---|\n`;
  for (const m of bySource.get(src.dir)!)
    top += `| ${link(m)} | ${m.section} | ${m.circle} | ${m.ours} | ${OUTCOME[m.outcome] ?? m.outcome} |\n`;
}
const lostOnly = all.filter(m => m.outcome === "cannot-express");
top += `\n## Expressiveness\n\n${lostOnly.length} of ${all.length} examples use a Circle feature with no -fsafe-cxx form; each folder shows the closest C++ and the error it gets.\n\n`;
top += `What these amount to, by group:\n\n` +
  `| Group | Examples | What is really lost |\n|---|---|---|\n` +
  `| Circle's own library unit tests | cell, ref_cell, rc, manually_drop, unsafe_cell tests | Nothing about safety: they test std2's API (an explicit constructor, a copyable \`T\`), which no other language has either. |\n` +
  `| \`safe\` as part of a function's type | 10-19, thread2 | Mostly syntax. -fsafe-cxx checks per file and per function, and its link check stops a checked file from calling an unchecked body. Lost: overloading a template on "checked callable". |\n` +
  `| Choice types and \`match\` | 62, 64, 65, match-test | Syntax. \`std::variant\` with \`std::visit\` checks exhaustiveness over alternatives ([64](examples/64-pattern-matching)); value and range patterns become \`if\`s. |\n` +
  `| Relocation | 60 | Syntax. Use after move is checked. |\n` +
  `| Interior mutability | 66, 67, 71, ref_cell tests | Partly real: monitor classes and \`_Guarded_by\` cover shared state, but a user-written \`ref_cell\` needs \`__unsafe\`. |\n` +
  `| Send and sync traits that follow template arguments | 69-73, thread1, thread3, sync | Real for library authors: std types are marked through API notes; user templates cannot yet inherit the marks. |\n` +
  `| Outlives constraints | 41, 42, 48, 52, 53, 74 | Real for library authors: lifetime parameters exist, \`'a: 'b\` does not. |\n\n` +
  `None of these lets unsafe code compile: a design -fsafe-cxx cannot express is refused, or written in a small \`__unsafe\` function that is checked by hand. The real gaps limit what a library author can write; application code in the ports (RE2, yaml-cpp) did not need them.\n\nOne line each:\n\n`;
for (const m of lostOnly) top += `- ${link(m)} (${m.section}): ${m.lost}\n`;
const partial = all.filter(m => m.outcome !== "cannot-express" && m.lost);
top += `\nExpressed, with something lost (${partial.length}):\n\n`;
for (const m of partial) top += `- ${link(m)} (${m.section}): ${m.lost}\n`;

const handled = vcount(/^handled/);
top += `\n## Claims summary\n\n| | Count | Share |\n|---|---|---|\n`;
top += `| **Claims in Why Safety Profiles Failed that -fsafe-cxx answers** (handled, or handled differently) | ${handled} of ${verdicts.length} | **${pct(handled, verdicts.length)}%** |\n`;
top += `| Claims answered in part | ${vcount(/^partial/)} of ${verdicts.length} | ${pct(vcount(/^partial/), verdicts.length)}% |\n`;
top += `| Claims not answered | ${vcount(/^gap/)} of ${verdicts.length} | ${pct(vcount(/^gap/), verdicts.length)}% |\n`;
// GitHub renders mermaid pies; a slice of 0 is left out.
// GitHub's dark theme gives the first slice a near-black fill, so colours are explicit. Mermaid hands out pie1..pieN
// largest slice first, so the colour list is sorted the same way to keep each label on its own colour.
const slices = [
  { label: "Handled", n: vcount(/^handled(?! differently)/), color: "#2e9e5b" },
  { label: "Handled differently", n: vcount(/^handled differently/), color: "#3b82c4" },
  { label: "Partly handled", n: vcount(/^partial/), color: "#d9a400" },
  { label: "Gap", n: vcount(/^gap/), color: "#d1495b" },
].filter(s => s.n).sort((a, b) => b.n - a.n);
const pieVars = slices.map((s, i) => `"pie${i + 1}": "${s.color}"`).join(", ");
top += "\n```mermaid\n" +
  `%%{init: {"theme": "base", "themeVariables": {${pieVars}, "pieSectionTextColor": "#ffffff", "pieTitleTextColor": "#888888", "pieLegendTextColor": "#888888", "pieStrokeColor": "#ffffff"}}}%%\n` +
  "pie showData title " + `${verdicts.length} claims in Why Safety Profiles Failed\n`;
for (const s of slices) top += `    "${s.label}" : ${s.n}\n`;
top += "```\n";
top += `\nDetails: [results by source](#results), [claims](#claims-in-why-safety-profiles-failed).\n`;
// Every example lands in exactly one row, so the rows add up to the totals. Per-source cells are plain counts;
// only the Total column carries a share, to keep the grid readable.
const row = (label: string, ...os: string[]) =>
  `| ${label} | ${SOURCES.map(s => count(bySource.get(s.dir)!, ...os)).join(" | ")} | ${count(all, ...os)} (${pct(count(all, ...os), all.length)}%) |\n`;
top += `\n## Results\n\nEach example is compiled by both Circle and -fsafe-cxx, and lands in exactly one row.\n\n| | ${SOURCES.map(s => s.short).join(" | ")} | **Total** |\n|---|${SOURCES.map(() => "---|").join("")}---|\n`;
top += row("**Both give the same verdict**", "agrees", "rewritten");
top += row("-fsafe-cxx is stricter: a compile error where Circle stops at run time, or a bug in legacy code Circle does not check", "stricter", "catches-legacy-bug");
top += row("-fsafe-cxx is weaker but still safe: it stops at run time where Circle gives a compile error, or allows a call Circle wants marked unsafe", "traps-instead", "unmarked-call");
top += row("**-fsafe-cxx rejects a safe program** (the cost of no new syntax)", "false-positive", "rewritten-differs");
top += row("**-fsafe-cxx accepts a memory error**", "accepts-memory-error");
top += row("Cannot be written for -fsafe-cxx (the closest C++ and its error are shown)", "cannot-express");
top += row("Not compared (not a complete program, or plain C++ already rejects it)", "not-code", "plain-cpp-rejects");
top += `| **Total** | ${SOURCES.map(s => `**${bySource.get(s.dir)!.length}**`).join(" | ")} | **${all.length}** |\n`;

// The safe programs we refuse, each with the plain C++ that we accept instead.
const refused = all.filter(m => m.outcome === "false-positive");
const rejectedRow = count(all, "false-positive", "rewritten-differs");
const noRewrite = refused.filter(m => !m.rewrite);
const declarations = all.filter(m => m.outcome === "rewritten-differs");
const folder = (m: Meta) => folderOf.get(m)!;
const shortWhy = (m: Meta) => m.our_error.replace(/^error: /, "").split(";")[0];
top += `\n## Safe programs -fsafe-cxx refuses, and what to write instead\n\n` +
  `-fsafe-cxx rejects ${rejectedRow} safe programs (the row above). ${refused.length} of them are complete programs, and ` +
  (noRewrite.length ? `${refused.length - noRewrite.length} have` : "every one has") +
  ` a rewrite in plain C++ that -fsafe-cxx accepts and that prints the same output and exits with the same code` +
  (noRewrite.length ? `; the rest cannot be rewritten without changing what the program does` : "") +
  `. The other ${declarations.length} (${declarations.map(link).join(", ")}) are Circle declarations with no program to run, so there is nothing to rewrite. ` +
  `Circle instead needs every program written in new syntax and against a new standard library.\n\n` +
  `| Example | Why -fsafe-cxx refuses it | The rewrite and what changed | Does safe Rust refuse the same shape? |\n|---|---|---|---|\n`;
for (const m of refused)
  top += `| [${folder(m)}](${folder(m)}) | ${shortWhy(m)} | [${m.rewrite}](${folder(m)}/${m.rewrite}): ${m.rewrite_change} | ${m.rust} |\n`;
const fp = (d: string) => [...folderOf.values()].find(f => f.endsWith(d));
const rw = (d: string) => { const f = fp(d)!, m = metaOf.get(f)!; return `[${d.split("-")[0]}](${f}/${m.rewrite})`; };
top += `\nThe Profiles paper says Profiles reject "a correct usage of f1" and "a sound call to f3", get \`f6\` wrong, and get most map member functions wrong (claims B4, B5 and B10 below). ` +
  `-fsafe-cxx refuses those programs too: \`f1\` (${link(metaOf.get(fp("02b-inferring-aliasing")!)!)}), \`f3\` (${link(metaOf.get(fp("02d-inferring-aliasing")!)!)}), ` +
  `\`f6\` (${link(metaOf.get(fp("04c-inferring-lifetimes")!)!)}, ${link(metaOf.get(fp("05c-inferring-lifetimes")!)!)}), and the map calls \`m.find(1)\` then \`it->second\` (${link(metaOf.get(fp("13a-c-is-too-irregular-for-profiles")!)!)}) ` +
  `and \`m.insert_or_assign(m.at(1), 5)\` (${link(metaOf.get(fp("13c-c-is-too-irregular-for-profiles")!)!)}). ` +
  `Each has an accepted rewrite (${["02b-inferring-aliasing", "02d-inferring-aliasing", "04c-inferring-lifetimes", "05c-inferring-lifetimes", "13a-c-is-too-irregular-for-profiles", "13c-c-is-too-irregular-for-profiles"].map(rw).join(", ")}): ` +
  `\`f1\` takes the vector instead of two iterators, \`f3\` is given a copy of \`vec1[2]\`, \`f6\` takes the map as a parameter, and the map calls use \`contains\` and \`at\` or a copied key. ` +
  `The cost is a local rewrite in plain C++: no new syntax, no annotations, no new library.\n`;



// The claims table is hand-written; its rows link to the programs below, whose
// verdicts are checked like the examples'.
const CLAIMS = "profiles-claims";
for (const d of readdirSync(CLAIMS).sort()) {
  const dir = join(CLAIMS, d);
  const m = JSON.parse(readFileSync(join(dir, "meta.json"), "utf8"));
  const page = `# Claim program ${d}\n\nBacks a row of [Claims in Why Safety Profiles Failed](../../README.md#claims-in-why-safety-profiles-failed); paper section ${m.section}.\n\n${m.explanation}\n`;
  emit(join(dir, "README.md"), page + programs(dir, m.ours, m.variants));
}
const claims = readFileSync("tools/claims.md", "utf8");
for (const [, target] of claims.matchAll(/\]\(([^)#]+)(#[^)]*)?\)/g))
  if (!/^https?:/.test(target) && !existsSync(target)) { failures++; console.log(`FAIL tools/claims.md links to missing ${target}`); }
top += "\n" + claims;
top += "\n" + readFileSync("tools/README.tail.md", "utf8");
emit("README.md", top);

console.log(`${all.length} examples, ${failures} failures`);
process.exit(failures ? 1 : 0);
