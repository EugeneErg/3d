// How fast the cores run: npm run speed
import { readFile } from "node:fs/promises";
import { scenes } from "../src/domain/scene.ts";
import { StiffEngine } from "../src/infrastructure/stiffEngine.ts";
import { WasmEngine } from "../src/infrastructure/wasmEngine.ts";
const engines = { soft: await WasmEngine.create(await readFile("build/matter.wasm")), stiff: await StiffEngine.create(await readFile("build/stiff.wasm")) };
for (const [id, scene] of Object.entries(scenes)) {
  if (scene.kind === "rope") continue;
  const engine = engines[scene.kind];
  engine.open(scene);
  for (const body of scene.bodies) engine.add(body);
  const seconds = scene.kind === "soft" ? 0.5 : 5, start = performance.now();
  let worst = 0;
  for (let i = 0; i < seconds * 60; i++) {
    const t = performance.now();
    engine.advance(1 / 60, 1e6);
    worst = Math.max(worst, performance.now() - t);
  }
  const mean = (performance.now() - start) / (seconds * 60);
  console.log(`${id}: ${engine.count()} pieces, ${mean.toFixed(1)} ms per frame of 16.7, worst ${worst.toFixed(0)} ms, ${Math.round(1670 / mean)} % of real time`);
}
