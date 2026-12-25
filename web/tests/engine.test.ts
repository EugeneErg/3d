// The contract every engine must keep. A GPU engine will have to pass the same file.
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import { test } from "node:test";
import { type Scene, scenes, type SoftScene, type StiffScene } from "../src/domain/scene.ts";
import { granite, ice as clearIce } from "../src/domain/stiff.ts";
import { hardened, steel } from "../src/domain/substance.ts";
import { ballSize, cornerSize, StiffEngine } from "../src/infrastructure/stiffEngine.ts";
import { pieceSize, WasmEngine } from "../src/infrastructure/wasmEngine.ts";

const soft = async () => WasmEngine.create(await readFile("build/matter.wasm"));
const stiff = async () => StiffEngine.create(await readFile("build/stiff.wasm"));
const all: readonly (readonly [string, Scene])[] = Object.entries(scenes);

function inside(at: ArrayLike<number>, vessel: readonly number[], what: string): void {
  for (let a = 0; a < 3; a++) assert.ok(at[a]! > -0.05 && at[a]! < vessel[a]! + 0.05, `${what} stays in the vessel: ${at[a]}`);
}
async function openStiff(scene: StiffScene) {
  const engine = await stiff();
  engine.open(scene);
  for (const body of scene.bodies) assert.ok(engine.add(body), "every body fits");
  return engine;
}

for (const [id, scene] of all)
  test(`scene "${id}" runs and nothing leaves the vessel`, async () => {
    if (scene.kind === "soft") {
      const engine = await soft();
      engine.open(scene);
      for (const body of (scene as SoftScene).bodies) assert.ok(engine.add(body));
      engine.advance(0.4, 1e6);
      const { count, data } = engine.pieces();
      assert.ok(count > 1000);
      for (let i = 0; i < count; i++) inside(data.subarray(i * pieceSize), scene.vessel, "piece");
    } else {
      const engine = await openStiff(scene);
      for (let i = 0; i < 60; i++) engine.advance(1 / 60, 1);
      const { corners, balls, drops, dropSize } = engine.shapes();
      for (let i = 0; i < corners.length; i += cornerSize) inside(corners.subarray(i), scene.vessel, "corner");
      for (let i = 0; i < balls.length; i += ballSize) inside(balls.subarray(i), scene.vessel, "ball");
      for (let i = 0; i < drops.length; i += dropSize) inside(drops.subarray(i), scene.vessel, "drop");
    }
  });

for (const id of ["blow", "bridge", "sand"] as const)
  test(`scene "${id}" comes to complete rest`, async () => {
    const engine = await openStiff(scenes[id]), look = () => { const { corners, balls } = engine.shapes(); return [...corners, ...balls]; };
    for (let i = 0; i < 480; i++) engine.advance(1 / 60, 1);
    const before = look();
    for (let i = 0; i < 60; i++) engine.advance(1 / 60, 1);
    assert.deepEqual(look(), before, "not a single number changes in a second");
  });

test("the same blow breaks frozen steel and only bends a warm one", async () => {
  const engine = await soft(), scene = scenes.temper;
  engine.open(scene);
  for (const body of scene.bodies) assert.ok(engine.add(body));
  engine.advance(0.35, 1e6);
  const { count, data } = engine.pieces();
  const broken = (from: number, to: number) => {
    let n = 0;
    for (let i = 0; i < count; i++) n += Number(data[i * pieceSize]! > from && data[i * pieceSize]! < to && data[i * pieceSize + 3]! % 1 > 0.4);
    return n;
  };
  assert.ok(broken(0.1, 0.7) > 50, `frozen: ${broken(0.1, 0.7)}`);
  assert.ok(broken(0.7, 1.3) < 10, `warm: ${broken(0.7, 1.3)}`);
});

test("advance does not run ahead of the asked time", async () => {
  const engine = await soft();
  engine.open(scenes.rubber);
  engine.add({ substance: hardened, shape: { kind: "ball", radius: 0.1 }, centre: [0.7, 0.8, 0.45], velocity: [0, 0, 0], temperature: 293 });
  assert.ok(Math.abs(engine.advance(0.05, 1e6) - 0.05) < 1e-5);
  assert.ok(engine.advance(1, 3) < 0.01, "respects the limit of steps");
});

test("a one metre column of steel carries its own weight", () => {
  assert.ok(steel.tensile! > steel.density * 9.81);
});

test("a ray finds the matter it points at", async () => {
  const engine = await openStiff(scenes.blow), hit = engine.pick([0.3, 0.4, 3], [0, 0, -1]);
  assert.ok(hit && Math.abs(hit[2] - 0.62) < 0.01, String(hit));
  assert.equal(engine.pick([0.3, 0.4, 3], [0, 0, 1]), null);
});

test("look and weight follow from one description of the substance", () => {
  assert.ok(Math.abs(granite.structure!.minerals.reduce((sum, m) => sum + m.share, 0) - 1) < 1e-9);
  assert.ok(granite.density > 2600 && granite.density < 2700, `granite ${granite.density}`);
  assert.ok(clearIce.density > 915 && clearIce.density < 918, `ice ${clearIce.density}`);
});
