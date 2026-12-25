// How fast the core runs: node web/tests/speed.mjs
import { readFile } from "node:fs/promises";
import { scenes } from "../src/domain/scene.ts";
import { WasmEngine } from "../src/infrastructure/wasmEngine.ts";
const engine = await WasmEngine.create(await readFile("build/matter.wasm"));
for (const [id, scene] of Object.entries(scenes)) {
  engine.open(scene);
  for (const body of scene.bodies) engine.add(body);
  engine.advance(0.3, 1e6); // lets the compiler warm up
  const start = performance.now();
  engine.advance(0.3, 1e6);
  const wall = (performance.now() - start) / 1000;
  console.log(`${id}: ${engine.pieces().count} pieces, ${Math.round((0.3 / wall) * 100)} % of real time`);
}
