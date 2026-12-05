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

const OUTCOME: Record<string, string> = {
  "agrees": "same verdict as Circle",
  "false-positive": "we reject safe code",
  "stricter": "we reject at compile time what Circle stops at run time",
  "catches-legacy-bug": "we reject a bug Circle compiles unchecked (legacy code)",
  "rewritten": "expressed differently, same verdict",
  "rewritten-differs": "expressed differently, we reject safe code",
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
const rows: Meta[] = [];
const lost: Meta[] = [];

for (const d of readdirSync("examples").sort()) {
  const dir = join("examples", d);
  const m: Meta = JSON.parse(readFileSync(join(dir, "meta.json"), "utf8"));
  rows.push(m);
  if (m.kind === "cannot-express") lost.push(m);

  let page = `# ${m.id}. ${m.section}\n\n`;
  page += `From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section ${m.section}.\n\n`;
  page += `| | Circle | -fsafe-cxx |\n|---|---|---|\n| Verdict | ${m.circle} | ${m.ours} |\n\n`;
  page += `**Result:** ${OUTCOME[m.outcome] ?? m.outcome}.\n\n${m.explanation}\n\n`;
  if (m.lost) page += `**What Circle can say that -fsafe-cxx cannot:** ${m.lost}\n\n`;

  if (existsSync(join(dir, "circle.cxx")))
    page += `## Circle (from the proposal)\n\n` + fence("cpp", readFileSync(join(dir, "circle.cxx"), "utf8"));

  for (const f of readdirSync(dir).filter(f => /^ours(-.*)?\.cpp$/.test(f)).sort()) {
    const c = compile(dir, f);
    let verdict = c.verdict;
    if (f === "ours.cpp") {
      const want = m.ours;
      if (want === "traps") verdict = runTrap(dir, f);
      // A rejection only counts if the file is valid C++ without the flag.
      if (c.verdict === "rejects" &&
          spawnSync(CXX, [...flags, "-D__unsafe=", "-fsyntax-only", f], { cwd: dir }).status !== 0) {
        failures++;
        console.log(`FAIL ${d}: ours.cpp is not valid C++ without -fsafe-cxx`);
      }
      if (want !== "n/a" && verdict !== want) {
        failures++;
        console.log(`FAIL ${d}: meta says ${want}, compiler ${verdict}`);
      }
    }
    const wantVariant = m.variants?.[f];
    if (f !== "ours.cpp" && wantVariant && verdict !== wantVariant) {
      failures++;
      console.log(`FAIL ${d}: ${f} expected ${wantVariant}, compiler ${verdict}`);
    }
    page += `\n## ${f === "ours.cpp" ? "-fsafe-cxx version" : "Variant " + f} (${verdict})\n\n`;
    page += fence("cpp", readFileSync(join(dir, f), "utf8"));
    if (c.out) page += `\nCompiler output:\n\n` + fence("text", c.out.split("\n").slice(0, 12).join("\n"));
  }
  if (existsSync(join(dir, "circle.cxx")) && existsSync(join(dir, "ours.cpp")))
    page += `\n## Diff\n\n` + fence("diff", unifiedDiff(dir, "circle.cxx", "ours.cpp"));

  const path = join(dir, "README.md");
  if (check) {
    if (!existsSync(path) || readFileSync(path, "utf8") !== page) { failures++; console.log(`STALE ${path}`); }
  } else writeFileSync(path, page);
}

// The summary counts come from meta.json, so a verdict change shows up here too.
const count = (o: string) => rows.filter(r => r.outcome === o).length;
let top = readFileSync("tools/README.head.md", "utf8");
const sum = (...os: string[]) => os.reduce((n, o) => n + count(o), 0);
top += `\n## Results\n\n| | Examples |\n|---|---|\n`;
top += `| **Memory errors -fsafe-cxx accepts** | **${count("accepts-memory-error")}** |\n`;
top += `| **Safe programs -fsafe-cxx rejects** | **${sum("false-positive", "rewritten-differs")}** |\n`;
top += `| Same verdict as Circle | ${sum("agrees", "rewritten")} (${count("rewritten")} of them rewritten in plain C++) |\n`;
top += `| Stricter than Circle (a compile error where Circle traps, or a bug in code Circle leaves unchecked) | ${sum("stricter", "catches-legacy-bug")} |\n`;
top += `| No -fsafe-cxx form (closest C++ and its error shown) | ${count("cannot-express")} |\n`;
top += `| Not a program (MIR, tables, compiler output) | ${count("not-code")} |\n`;
top += `| **Total** | **${rows.length}** |\n`;
top += `\n## What -fsafe-cxx cannot express\n\n`;
for (const m of lost) top += `- [${m.id}](examples/${readdirSync("examples").find(d => d.startsWith(m.id + "-"))}): ${m.lost}\n`;
top += `\n## Every example\n\n| # | Section | Circle | -fsafe-cxx | Result |\n|---|---|---|---|---|\n`;
for (const m of rows) {
  const d = readdirSync("examples").find(x => x.startsWith(m.id + "-"));
  top += `| [${m.id}](examples/${d}) | ${m.section} | ${m.circle} | ${m.ours} | ${OUTCOME[m.outcome] ?? m.outcome} |\n`;
}
top += "\n" + readFileSync("tools/README.tail.md", "utf8");
if (check) {
  if (readFileSync("README.md", "utf8") !== top) { failures++; console.log("STALE README.md"); }
} else writeFileSync("README.md", top);

if (rows.length < 29) { failures++; console.log(`FAIL only ${rows.length} examples found`); }
console.log(`${rows.length} examples, ${failures} failures`);
process.exit(failures ? 1 : 0);
