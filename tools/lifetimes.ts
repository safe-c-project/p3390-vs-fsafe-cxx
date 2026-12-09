// Gate for lifetimes/: every line marked `// ERROR` gets an -fsafe-cxx error, and nothing else does.
// An error may land up to two lines above its marker (a parameter reported at the declaration).
//   CXX=/path/to/clang++ bun tools/lifetimes.ts
import { spawnSync } from "child_process";
import { readdirSync, readFileSync } from "fs";
import { join } from "path";

const CXX = process.env.CXX ?? "clang++";
const dir = join(import.meta.dir, "..", "lifetimes");
const flags = ["-std=c++23", "-w", "-fno-color-diagnostics", "-fsafe-cxx", "-fsyntax-only"];
if (process.platform === "darwin") {
  const sdk = spawnSync("xcrun", ["--show-sdk-path"]).stdout.toString().trim();
  flags.push("-isysroot", sdk, "-isystem", `${sdk}/usr/include/c++/v1`);
}

let bad = 0;
const files = readdirSync(dir).filter(f => f.endsWith(".cpp")).sort();
for (const f of files) {
  const marked = readFileSync(join(dir, f), "utf8").split("\n")
    .flatMap((l, i) => (/\/\/ ERROR/.test(l) ? [i + 1] : []));
  const out = spawnSync(CXX, [...flags, f], { cwd: dir }).stderr.toString();
  const errs = [...out.matchAll(new RegExp(`^${f.replace(".", "\\.")}:(\\d+):\\d+: error:`, "gm"))].map(m => +m[1]);
  const near = (e: number, m: number) => e <= m && e >= m - 1;
  const stray = errs.filter(e => !marked.some(m => near(e, m)));
  const missed = marked.filter(m => !errs.some(e => near(e, m)));
  const ok = stray.length === 0 && missed.length === 0;
  if (!ok) bad++;
  console.log(`${ok ? "ok  " : "FAIL"} ${f}${stray.length ? ` unexpected errors at ${stray}` : ""}${missed.length ? ` no error at ${missed}` : ""}`);
}
console.log(`${files.length - bad}/${files.length} pass`);
process.exit(bad ? 1 : 0);
