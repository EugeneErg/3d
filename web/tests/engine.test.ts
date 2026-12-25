// The contract every engine must keep. A GPU engine will have to pass the same file.
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import { test } from "node:test";
import { type Scene, scenes, type SoftScene, type StiffScene } from "../src/domain/scene.ts";
import { granite, ice as clearIce } from "../src/domain/stiff.ts";
import { hardened } from "../src/domain/substance.ts";
import { ballSize, cornerSize, StiffEngine } from "../src/infrastructure/stiffEngine.ts";
import { pieceSize, WasmEngine } from "../src/infrastructure/wasmEngine.ts";

const soft = async () => WasmEngine.create(await readFile("build/matter.wasm"));
const stiff = async () => StiffEngine.create(await readFile("build/stiff.wasm"));
const all = (Object.entries(scenes) as [string, Scene][]).filter((e): e is [string, SoftScene | StiffScene] => e[1].kind !== "rope" && e[0] !== "space");

function inside(at: ArrayLike<number>, vessel: readonly number[], what: string): void {
  for (let a = 0; a < 3; a++) assert.ok(at[a]! > -0.05 && at[a]! < vessel[a]! + 0.05, `${what} stays in the vessel: ${at[a]}`);
}
const same = (a: Float32Array, b: Float32Array) => a.length === b.length && a.every((x, i) => x === b[i]);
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

for (const id of ["blow", "bridge", "sand", "temper"] as const)
  test(`scene "${id}" comes to complete rest`, async () => {
    const engine = await openStiff(scenes[id]), look = () => { const { corners, balls, drops } = engine.shapes(); return [corners.slice(), balls.slice(), drops.slice()]; };
    for (let i = 0; i < 900; i++) engine.advance(1 / 60, 1);
    const before = look();
    for (let i = 0; i < 60; i++) engine.advance(1 / 60, 1);
    for (const [n, now] of look().entries()) assert.ok(same(now, before[n]!), "not a single number changes in a second");
  });

test("water and what floats in it come to rest", async () => {
  const engine = await openStiff({ ...scenes.water, heatPace: 0 }); // melting ice would go on moving it
  for (let i = 0; i < 900; i++) engine.advance(1 / 60, 1);
  const { drops, dropSize } = engine.shapes(), before = drops.slice();
  for (let i = 0; i < 60; i++) engine.advance(1 / 60, 1);
  let moved = 0;
  const now = engine.shapes().drops;
  for (let i = 0; i < Math.min(before.length, now.length); i += dropSize) for (let a = 0; a < 3; a++) moved = Math.max(moved, Math.abs(now[i + a]! - before[i + a]!));
  assert.ok(moved < 1e-3, `moved ${moved} m in a second`);
});

test("in space matter gathers round the mass and orbits stay round", async () => {
  const engine = await openStiff(scenes.space), [cx, cy, cz] = scenes.space.planets[0]!.centre;
  const away = () => { const { balls } = engine.shapes(), r: number[] = []; for (let i = 0; i < balls.length; i += ballSize) r.push(Math.hypot(balls[i]! - cx, balls[i + 1]! - cy, balls[i + 2]! - cz)); return r; };
  const before = away();
  for (let i = 0; i < 360; i++) engine.advance(1 / 60, 1);
  const after = away();
  for (let i = 1; i <= 12; i++) assert.ok(Math.abs(after[i]! / before[i]! - 1) < 0.05, `orbit ${before[i]} -> ${after[i]}`);
  const grains = after.slice(13).sort((a, b) => a - b), middle = grains[Math.floor(grains.length / 2)]!;
  assert.ok(middle < 0.3, `half of the sand lies within ${middle} m of the centre, the stone ends at 0.2`);
});

test("rubber comes to complete rest", async () => {
  const engine = await soft();
  engine.open(scenes.rubber);
  for (const body of scenes.rubber.bodies) engine.add(body);
  engine.advance(8, 1e6);
  const before = engine.pieces().data.slice();
  engine.advance(1, 1e6);
  assert.ok(same(engine.pieces().data, before));
});

test("the same blow breaks frozen iron, bends a warm bar and folds a hot one", async () => {
  const engine = await openStiff(scenes.temper);
  for (let i = 0; i < 24; i++) engine.advance(1 / 60, 1);
  const { corners } = engine.shapes(), lowest = [9, 9, 9], torn = [0, 0, 0];
  for (let i = 0; i < corners.length; i += cornerSize) {
    if (Math.floor(corners[i + 9]!) !== 1) continue; // the second substance of the scene is the iron
    const bar = Math.min(2, Math.max(0, Math.round((corners[i]! - 0.4) / 0.6)));
    lowest[bar] = Math.min(lowest[bar]!, corners[i + 1]!);
    torn[bar]! += Number(corners[i + 9]! % 1 > 0.4);
  }
  assert.ok(torn[0]! > 0 && torn[1] === 0 && torn[2] === 0, `torn ${torn}`);
  assert.ok(lowest[1]! < 0.325 && lowest[1]! > 0.2, `warm ${lowest[1]}`);
  assert.ok(lowest[2]! < 0.2, `hot ${lowest[2]}`);
});

test("advance does not run ahead of the asked time", async () => {
  const engine = await soft();
  engine.open(scenes.rubber);
  engine.add({ substance: hardened, shape: { kind: "ball", radius: 0.1 }, centre: [0.7, 0.8, 0.45], velocity: [0, 0, 0], temperature: 293 });
  assert.ok(Math.abs(engine.advance(0.05, 1e6) - 0.05) < 1e-5);
  assert.ok(engine.advance(1, 3) < 0.01, "respects the limit of steps");
});

test("melted ice stays in the vessel as water", async () => {
  const engine = await openStiff(scenes.melt), kilograms = () => [...engine.note()!.replace(/^.*?лёд/, "").matchAll(/[\d,]+/g)].map((m) => Number(m[0].replace(",", ".")));
  const before = kilograms().reduce((a, b) => a + b);
  for (let i = 0; i < 1800; i++) engine.advance(1 / 60, 1);
  const [solid, liquid, steam = 0] = kilograms();
  assert.ok(solid! < 0.5, `ice left ${solid}`);
  assert.ok(liquid! > 0.95 * before, `water ${liquid} of ${before}, steam ${steam}`);
});

test("cold ice first grows in icy water, then melts", async () => {
  const engine = await openStiff(scenes.water), ice = () => Number(/лёд ([\d,]+)/.exec(engine.note()!)![1]!.replace(",", ".")), start = ice();
  for (let i = 0; i < 120; i++) engine.advance(1 / 60, 1);
  const grown = ice();
  for (let i = 0; i < 1200; i++) engine.advance(1 / 60, 1);
  assert.ok(grown > start * 1.05 && ice() < grown, `${start} -> ${grown} -> ${ice()} kg`);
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
