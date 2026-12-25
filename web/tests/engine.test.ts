// The contract every MatterEngine must keep. A GPU engine will have to pass the same file.
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import { test } from "node:test";
import type { MatterEngine } from "../src/application/ports.ts";
import { ball, scenes } from "../src/domain/scene.ts";
import { ice, metal, stone } from "../src/domain/substance.ts";
import { WasmEngine } from "../src/infrastructure/wasmEngine.ts";

const create = async (): Promise<MatterEngine> => WasmEngine.create(await readFile("build/matter.wasm"));

for (const [id, scene] of Object.entries(scenes))
  test(`scene "${id}" stands still under its own weight`, async () => {
    const engine = await create();
    engine.open(scene);
    for (const body of scene.bodies) assert.ok(engine.add(body), "every body fits");
    engine.advance(0.4, 1e6);
    const { count, data } = engine.pieces();
    assert.ok(count > 1000);
    let broken = 0;
    for (let i = 0; i < count; i++) {
      for (let a = 0; a < 3; a++) {
        const x = data[i * 4 + a];
        assert.ok(x > -0.05 && x < scene.vessel[a] + 0.05, `piece ${i} stays in the vessel: ${x}`);
      }
      broken += Number(data[i * 4 + 3] % 1 > 0.4);
    }
    assert.equal(broken, 0, "nothing breaks by itself");
  });

test("advance does not run ahead of the asked time", async () => {
  const engine = await create();
  engine.open(scenes.row);
  engine.add(ball(metal, [1, 1, 0.5], 0.1));
  assert.ok(Math.abs(engine.advance(0.05, 1e6) - 0.05) < 1e-5);
  assert.ok(engine.advance(1, 3) < 0.01, "respects the limit of steps");
});

test("a one metre column of any solid carries its own weight", () => {
  for (const s of [stone, ice, metal]) {
    const load = s.density * 9.81 * 1;
    assert.ok(s.strength > load, `${s.name}: strength ${s.strength} Pa, load ${Math.round(load)} Pa`);
  }
});
