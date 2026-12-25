// The contract every MatterEngine must keep. A GPU engine will have to pass the same file.
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import { test } from "node:test";
import { type MatterEngine, pieceSize } from "../src/application/ports.ts";
import { ball, type Scene, scenes } from "../src/domain/scene.ts";
import { ice, steel, stone } from "../src/domain/substance.ts";
import { WasmEngine } from "../src/infrastructure/wasmEngine.ts";

const create = async (): Promise<MatterEngine> => WasmEngine.create(await readFile("build/matter.wasm"));

test("the same blow breaks frozen steel and only bends a warm one", async () => {
  const engine = await create(), scene = scenes.temper;
  engine.open(scene);
  for (const body of scene.bodies) assert.ok(engine.add(body));
  engine.advance(0.35, 1e6);
  const { count, data } = engine.pieces();
  const broken = (from: number, to: number) => {
    let n = 0;
    for (let i = 0; i < count; i++) n += Number(data[i * pieceSize] > from && data[i * pieceSize] < to && data[i * pieceSize + 3] % 1 > 0.4);
    return n;
  };
  assert.ok(broken(0.1, 0.7) > 50, `frozen: ${broken(0.1, 0.7)}`);
  assert.ok(broken(0.7, 1.3) < 10, `warm: ${broken(0.7, 1.3)}`);
});

const peaceful: readonly (readonly [string, Scene])[] = Object.entries(scenes).filter(([id]) => id !== "temper");
for (const [id, scene] of peaceful)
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
        const x = data[i * pieceSize + a];
        assert.ok(x > -0.05 && x < scene.vessel[a] + 0.05, `piece ${i} stays in the vessel: ${x}`);
      }
      broken += Number(!scene.bodies[0]!.broken && data[i * pieceSize + 3] % 1 > 0.4);
    }
    assert.equal(broken, 0, "nothing breaks by itself");
  });

test("advance does not run ahead of the asked time", async () => {
  const engine = await create();
  engine.open(scenes.row);
  engine.add(ball(steel, [1, 1, 0.5], 0.1));
  assert.ok(Math.abs(engine.advance(0.05, 1e6) - 0.05) < 1e-5);
  assert.ok(engine.advance(1, 3) < 0.01, "respects the limit of steps");
});

test("a one metre column of any solid carries its own weight", () => {
  for (const s of [stone, ice, steel]) {
    const load = s.density * 9.81 * 1;
    assert.ok(s.tensile! > load, `${s.name}: strength ${s.tensile!} Pa, load ${Math.round(load)} Pa`);
  }
});
