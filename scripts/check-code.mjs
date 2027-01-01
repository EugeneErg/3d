// Сторож устройства: кто на кого вправе ссылаться, нет ли мёртвого кода и одного и того же, записанного дважды.
import { readFile, readdir } from "node:fs/promises";
import { dirname, join, relative } from "node:path";

/** Слои ядра снизу вверх: каждый видит только то, что перечислено. Физика (ways) не знает о картинке, картинка читает физику через ways/sight. */
const SEES = {
  math: [], device: [], matter: ["math"], laws: ["math", "matter"], body: ["math"], world: ["math", "matter", "body"],
  ways: ["math", "device", "matter", "laws", "body", "world", "../build/core.wasm"], view: ["math", "device", "matter", "laws", "body", "world", "ways/sight"],
  page: ["math", "device", "matter", "laws", "body", "world", "ways", "view", "../pages/tally"], tests: ["math", "device", "matter", "laws", "body", "world", "ways", "view"],
};
/** Частицы и тела – соседи: общее у них лежит рядом, а друг о друге они не знают. Обоих знает только берег (shore), а его – никто. */
const APART = [[/^ways\/gpu\/bodies\//, /^ways\/gpu\/(?!bodies\/|census)/], [/^ways\/gpu\/(?!bodies\/|shore\/)/, /^ways\/gpu\/bodies\//], [/^ways\/gpu\/(?!shore\/)/, /^ways\/gpu\/shore\//]];

const files = (await readdir("engine", { recursive: true })).filter(f => /\.(ts|wgsl)$/.test(f)).map(f => f.replaceAll("\\", "/")), text = new Map(), bad = [];
for (const f of files) text.set(f, await readFile(join("engine", f), "utf8"));
const bare = s => s.replace(/\/\/.*|\/\*[\s\S]*?\*\//g, "");

for (const [f, s] of text) if (f.endsWith(".ts")) for (const [, to] of s.matchAll(/from "(\.[^"]+)"/g)) {
  const there = relative(".", join(dirname(f), to)).replaceAll("\\", "/"), [mine] = f.split("/"), [theirs] = there.split("/");
  if (mine !== theirs && !SEES[mine]?.some(ok => ok === theirs || there.startsWith(ok))) bad.push(`${f} – слой «${mine}» не должен знать о «${there}»`);
  for (const [who, whom] of APART) if (who.test(f) && whom.test(there)) bad.push(`${f} – частицы и тела не должны знать друг о друге: ${there}`);
}

const shaders = [...text].filter(([f]) => f.endsWith(".wgsl")).map(([f, s]) => [f, bare(s)]), all = shaders.map(([, s]) => s).join("\n"), scripts = [...text].filter(([f]) => f.endsWith(".ts")).map(([, s]) => s).join("\n");
const times = (where, name) => where.split(new RegExp(`(?<![A-Za-z_0-9])${name}(?![A-Za-z_0-9])`)).length - 1, consts = new Map(), bodies = new Map();
for (const [f, s] of shaders) {
  for (const [, name] of s.matchAll(/\b(?:fn|const|struct|override)\s+([A-Za-z_]\w*)/g)) if (!["main", "fs", "vs"].includes(name) && times(all, name) < 2 && !scripts.includes(`"${name}"`) && !new RegExp(`\\b${name}\\b\\s*[,:}]`).test(scripts)) bad.push(`${f} – ${name} никому не нужно`);
  // Одно число под одним именем в двух файлах: разойдутся – никто не заметит. Мелкие целые и метки повторяются законно.
  for (const [, name, v] of s.matchAll(/\bconst (\w+)\s*=\s*(-?[\d.]+(?:e-?\d+)?)[fu]?\s*;/g)) { const key = `${name} = ${v}`; if (Math.abs(Number(v)) > 10 || v.includes(".")) consts.set(key, [...(consts.get(key) ?? []), f]); }
  for (const m of s.matchAll(/\bfn (\w+)\(/g)) { let i = s.indexOf("{", m.index), d = 0, j = i; do { d += s[j] === "{" ? 1 : s[j] === "}" ? -1 : 0; j++; } while (d); const key = s.slice(i, j).replace(/\s+/g, ""); if (key.length > 24 && m[1] !== "main") bodies.set(key, [...(bodies.get(key) ?? []), `${f} ${m[1]}`]); }
}
for (const [key, where] of consts) if (where.length > 1) bad.push(`${key} записано дважды: ${where.join(", ")}`);
for (const where of bodies.values()) if (where.length > 1) bad.push(`одно и то же дважды: ${where.join(", ")}`);
if (bad.length) { console.error(bad.join("\n")); process.exit(1); }
