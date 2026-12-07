// Builds README.md for every example and the top-level README from each
// example's meta.json, compiling ours.cpp (and its variants) with -fsafe-cxx to
// record the real verdict and errors. --check only verifies that every
// verdict still matches meta.json and that the generated files are current.
//
// Usage: CXX=/path/to/clang++ bun tools/gen.ts [--check]
import { readdirSync, readFileSync, writeFileSync, existsSync } from "fs";
import { spawnSync } from "child_process";
import { tmpdir } from "os";
import { join } from "path";

const CXX = process.env.CXX ?? "clang++";
const check = process.argv.includes("--check");
const flags = ["-std=c++23", "-w", "-fno-color-diagnostics"];
if (process.platform === "darwin") {
  const sdk = spawnSync("xcrun", ["--show-sdk-path"]).stdout.toString().trim();
  flags.push("-isysroot", sdk, "-isystem", `${sdk}/usr/include/c++/v1`);
}

type Meta = {
  id: string; section: string; kind: string; circle: string; ours: string;
  our_error: string; explanation: string; lost: string; outcome: string;
  variants?: Record<string, string>;
};

type Source = { dir: string; title: string; short: string; cite: string; theirs: string; min: number };
const SOURCES: Source[] = [
  { dir: "examples", title: "The Safe C++ proposal", short: "P3390 examples", theirs: "Circle", min: 78,
    cite: "From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html))" },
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

const bySource = new Map<string, Meta[]>();
const folderOf = new Map<Meta, string>();
for (const src of SOURCES) {
  const rows: Meta[] = [];
  bySource.set(src.dir, rows);
  for (const d of readdirSync(src.dir).sort()) {
    const dir = join(src.dir, d);
    const m: Meta = JSON.parse(readFileSync(join(dir, "meta.json"), "utf8"));
    rows.push(m);
    folderOf.set(m, dir);

    let page = `# ${m.id}. ${m.section}\n\n${src.cite}.\n\n`;
    page += `| | ${src.theirs} | -fsafe-cxx |\n|---|---|---|\n| Verdict | ${m.circle} | ${m.ours} |\n\n`;
    page += `**Result:** ${OUTCOME[m.outcome] ?? m.outcome}.\n\n${m.explanation}\n\n`;
    if (m.lost) page += `**What Circle can say that -fsafe-cxx cannot:** ${m.lost}\n\n`;
    if (existsSync(join(dir, "circle.cxx")))
      page += `## Original\n\n` + fence("cpp", readFileSync(join(dir, "circle.cxx"), "utf8"));

    page += programs(dir, m.ours, m.variants, m.outcome === "plain-cpp-rejects");
    if (existsSync(join(dir, "circle.cxx")) && existsSync(join(dir, "ours.cpp")))
      page += `\n## Diff\n\n` + fence("diff", unifiedDiff(dir, "circle.cxx", "ours.cpp"));
    emit(join(dir, "README.md"), page);
  }
  if (rows.length < src.min) { failures++; console.log(`FAIL only ${rows.length} examples in ${src.dir}`); }
}

// The summary counts come from meta.json, so a verdict change shows up here too.
const count = (rows: Meta[], ...os: string[]) => rows.filter(r => os.includes(r.outcome)).length;
const all = SOURCES.flatMap(s => bySource.get(s.dir)!);
const cols = [...SOURCES.map(s => bySource.get(s.dir)!), all];
const pct = (n: number, d: number) => (d ? Math.round((100 * n) / d) : 0);
const line = (label: string, ...os: string[]) => `| ${label} | ${cols.map(r => `${count(r, ...os)} (${pct(count(r, ...os), r.length)}%)`).join(" | ")} |\n`;
const link = (m: Meta) => `[${m.id}](${folderOf.get(m)})`;

let top = readFileSync("tools/README.head.md", "utf8");
const claimsText = readFileSync("tools/claims.md", "utf8");
const verdicts = [...claimsText.matchAll(/^\| [AB]\d+ \|.*\| ([^|]*) \|\s*$/gm)].map(m => m[1].trim());
const vcount = (p: RegExp) => verdicts.filter(v => p.test(v)).length;
const compared = all.filter(m => !["not-code", "plain-cpp-rejects"].includes(m.outcome));
const ok = count(compared, "agrees", "rewritten", "stricter", "catches-legacy-bug", "traps-instead", "unmarked-call");
top += `\n## Summary\n\n| | Count | Share |\n|---|---|---|\n`;
top += `| **Code examples handled safely (same verdict as Circle, stricter, or a run-time trap instead of an error)** | ${ok} of ${compared.length} | **${pct(ok, compared.length)}%** |\n`;
top += `| Memory errors -fsafe-cxx accepts | ${count(compared, "accepts-memory-error")} of ${compared.length} | ${pct(count(compared, "accepts-memory-error"), compared.length)}% |\n`;
top += `| Safe programs -fsafe-cxx rejects | ${count(compared, "false-positive", "rewritten-differs")} of ${compared.length} | ${pct(count(compared, "false-positive", "rewritten-differs"), compared.length)}% |\n`;
top += `| Circle features with no -fsafe-cxx form | ${count(compared, "cannot-express")} of ${compared.length} | ${pct(count(compared, "cannot-express"), compared.length)}% |\n`;
const handled = vcount(/^handled/);
top += `| **Claims in Why Safety Profiles Failed that -fsafe-cxx answers** (handled, or handled differently) | ${handled} of ${verdicts.length} | **${pct(handled, verdicts.length)}%** |\n`;
top += `| Claims answered in part | ${vcount(/^partial/)} of ${verdicts.length} | ${pct(vcount(/^partial/), verdicts.length)}% |\n`;
top += `| Claims not answered | ${vcount(/^gap/)} of ${verdicts.length} | ${pct(vcount(/^gap/), verdicts.length)}% |\n`;
// GitHub renders mermaid pies; a slice of 0 is left out, so the accepted
// memory errors are stated in the title instead.
const slice = (label: string, n: number) => (n ? `    "${label}" : ${n}\n` : "");
top += "\n```mermaid\npie showData title " + `${compared.length} examples compared: ${count(compared, "accepts-memory-error")} memory errors accepted\n`;
top += slice("Same result as Circle", count(compared, "agrees", "rewritten"));
top += slice("Safer than Circle", count(compared, "stricter", "catches-legacy-bug"));
top += slice("Safe, traps at run time", count(compared, "traps-instead", "unmarked-call"));
top += slice("Circle syntax, no C++ form", count(compared, "cannot-express"));
top += slice("Safe code rejected", count(compared, "false-positive", "rewritten-differs"));
top += slice("Memory error accepted", count(compared, "accepts-memory-error"));
top += "```\n";
top += "\n```mermaid\npie showData title " + `${verdicts.length} claims in Why Safety Profiles Failed\n`;
top += slice("Handled", vcount(/^handled(?! differently)/));
top += slice("Handled differently", vcount(/^handled differently/));
top += slice("Partly handled", vcount(/^partial/));
top += slice("Gap", vcount(/^gap/));
top += "```\n";
top += `\nDetails: [results by source](#results), [claims](#claims-in-why-safety-profiles-failed), [what -fsafe-cxx cannot express](#what--fsafe-cxx-cannot-express).\n`;
top += `\n## Results\n\nOne column per source; each cell is a count of examples and its share of that source.\n\n| | ${SOURCES.map(s => s.short).join(" | ")} | **Total** |\n|---|${SOURCES.map(() => "---|").join("")}---|\n`;
top += line("**Memory errors -fsafe-cxx accepts**", "accepts-memory-error");
top += line("**Safe programs -fsafe-cxx rejects**", "false-positive", "rewritten-differs");
top += line("Same verdict", "agrees", "rewritten");
top += line("Stricter (compile error where Circle traps, or a bug in code Circle leaves unchecked)", "stricter", "catches-legacy-bug");
top += line("Weaker but safe (traps where Circle rejects, or an unmarked call)", "traps-instead", "unmarked-call");
top += line("No -fsafe-cxx form (closest C++ and its error shown)", "cannot-express");
top += line("Not compared (not a program, or plain C++ already rejects it)", "not-code", "plain-cpp-rejects");
top += `| **Total** | ${cols.map(r => `**${r.length}**`).join(" | ")} |\n`;

for (const m of all)
  if (m.outcome === "accepts-memory-error") top += `\nMemory error accepted, ${link(m)}: ${m.explanation}\n`;


for (const src of SOURCES) {
  top += `\n## ${src.title}\n\n| # | Section | ${src.theirs} | -fsafe-cxx | Result |\n|---|---|---|---|---|\n`;
  for (const m of bySource.get(src.dir)!)
    top += `| ${link(m)} | ${m.section} | ${m.circle} | ${m.ours} | ${OUTCOME[m.outcome] ?? m.outcome} |\n`;
}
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
top += `\n## What -fsafe-cxx cannot express\n\n`;
for (const m of all) if (m.kind === "cannot-express") top += `- ${link(m)}: ${m.lost}\n`;
top += "\n" + readFileSync("tools/README.tail.md", "utf8");
emit("README.md", top);

console.log(`${all.length} examples, ${failures} failures`);
process.exit(failures ? 1 : 0);
