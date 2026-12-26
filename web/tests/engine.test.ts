// The contract every engine must keep. A GPU engine will have to pass the same file.
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import { test } from "node:test";
import { type Scene, scenes, type StiffScene } from "../src/domain/scene.ts";
import { granite, ice as clearIce, steel } from "../src/domain/stiff.ts";
import { FlowEngine } from "../src/infrastructure/flowEngine.ts";
import { regions, silvered } from "../src/infrastructure/mirrors.ts";
import { ballSize, cornerSize, StiffEngine } from "../src/infrastructure/stiffEngine.ts";

const stiff = async () => StiffEngine.create(await readFile("build/stiff.wasm"));
const all = (Object.entries(scenes) as [string, Scene][]).filter((e): e is [string, StiffScene] => e[1].kind !== "rope" && e[1].kind !== "flow" && e[0] !== "space");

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
      const engine = await openStiff(scene);
      for (let i = 0; i < 60; i++) engine.advance(1 / 60, 1);
      const { corners, balls, drops, dropSize } = engine.shapes();
      for (let i = 0; i < corners.length; i += cornerSize) inside(corners.subarray(i), scene.vessel, "corner");
      for (let i = 0; i < balls.length; i += ballSize) inside(balls.subarray(i), scene.vessel, "ball");
      for (let i = 0; i < drops.length; i += dropSize) inside(drops.subarray(i), scene.vessel, "drop");
  });

test("the new core: wax keeps its mass and cools in cold water", async () => {
  const engine = await FlowEngine.create(await readFile("build/flow.wasm")), scene = scenes.wax;
  engine.open(scene);
  for (const body of scene.bodies) engine.add(body);
  const before = engine.count();
  engine.use({ bath: 293 } as never);
  for (let i = 0; i < 1500; i++) engine.advance(1 / 60, 1);
  assert.equal(engine.count(), before, "no parcel is lost");
  assert.ok(Number(/воск (\d+)/.exec(engine.note())![1]) < 58, engine.note());
  const { corners } = engine.shapes();
  assert.ok(corners.length > 0, "there is something to see");
  for (let i = 0; i < corners.length; i += cornerSize) inside(corners.subarray(i), scene.vessel, "corner");
});

test("the new core: a scene opened after another runs exactly as if it were the first", async () => {
  const binary = await readFile("build/flow.wasm");
  const run = (engine: FlowEngine, id: "kettle" | "distil" | "rime") => {
    const scene = scenes[id];
    engine.open(scene);
    for (const body of scene.bodies) assert.ok(engine.add(body), "every body fits");
    for (let i = 0; i < 25; i++) engine.advance(1 / 60, 8);
    return engine.shapes().corners.slice();
  };
  const worn = await FlowEngine.create(binary);
  for (const id of ["kettle", "distil", "rime", "kettle"] as const) assert.ok(same(run(worn, id), run(await FlowEngine.create(binary), id)), id);
});

test("a scene opened after any other runs exactly as if it were the first", async () => {
  const run = (engine: StiffEngine, scene: StiffScene) => {
    engine.open(scene);
    for (const body of scene.bodies) engine.add(body);
    for (let i = 0; i < 40; i++) engine.advance(1 / 60, 1);
    const { corners, balls, drops } = engine.shapes();
    return [corners.slice(), balls.slice(), drops.slice()];
  };
  const worn = await stiff(), leaks: string[] = [];
  let last = "";
  for (const id of ["sand", "melt", "water", "blow", "sand", "ice", "rubber", "melt", "bridge", "water", "mirror", "sand"] as const) {
    const old = run(worn, scenes[id]), fresh = run(await stiff(), scenes[id]);
    if (!old.every((x, i) => same(x, fresh[i]!))) leaks.push(`${id} after ${last}`);
    last = id;
  }
  assert.deepEqual(leaks, []);
});

for (const id of ["blow", "bridge", "sand", "temper"] as const)
  test(`scene "${id}" comes to complete rest`, async () => {
    // places and turns; warmth and dew may go on changing on a body at rest
    const engine = await openStiff(scenes[id]), look = () => { const { corners, balls, drops } = engine.shapes(); return [corners.filter((_, i) => i % cornerSize < 9), balls.filter((_, i) => i % ballSize < 8), drops.slice()]; };
    for (let i = 0; i < 900; i++) engine.advance(1 / 60, 1);
    const before = look();
    for (let i = 0; i < 60; i++) engine.advance(1 / 60, 1);
    for (const [n, now] of look().entries()) assert.ok(same(now, before[n]!), "not a single number changes in a second");
  });

test("water and what floats in it come to complete rest", async () => {
  const engine = await openStiff({ ...scenes.water, heatPace: 0 }); // melting ice would go on moving it
  for (let i = 0; i < 1800; i++) engine.advance(1 / 60, 1);
  const before = engine.shapes().drops.slice();
  assert.ok(engine.still());
  engine.advance(1 / 60, 1);
  assert.ok(same(engine.shapes().drops, before));
});

test("in space orbits round one mass stay round, and clouds of sand gather into a moon and a cover of the planet", async () => {
  const { attraction: _, ...space } = scenes.space;
  const calm = await openStiff({ ...space, bodies: space.bodies.slice(0, 13) }), [cx, cy, cz] = space.planets[0]!.centre;
  const away = () => { const { balls } = calm.shapes(), r: number[] = []; for (let i = 0; i < balls.length; i += ballSize) r.push(Math.hypot(balls[i]! - cx, balls[i + 1]! - cy, balls[i + 2]! - cz)); return r; };
  const before = away();
  for (let i = 0; i < 360; i++) calm.advance(1 / 60, 1);
  const after = away();
  for (let i = 1; i <= 12; i++) assert.ok(Math.abs(after[i]! / before[i]! - 1) < 0.05, `orbit ${before[i]} -> ${after[i]}`);

  const engine = await openStiff(scenes.space);
  for (let i = 0; i < 600; i++) engine.advance(1 / 60, 1);
  const { dune, balls } = engine.shapes(), far = dune!.blocks.map(({ at }) => Math.hypot(at[0] - cx, at[1] - cy, at[2] - cz)).sort((a, b) => a - b);
  assert.equal(far.length, 2, "one heap on the planet, one moon");
  assert.ok(far[0]! < 0.001 && far[1]! > 0.6 && far[1]! < 1.2, `the moon is ${far[1]} m away`);
  assert.ok(balls.length / ballSize < 100, "hardly any grain is left alone");
});

test("rubber and what lies on it come to complete rest", async () => {
  const engine = await openStiff(scenes.rubber);
  for (let i = 0; i < 900; i++) engine.advance(1 / 60, 1);
  const before = engine.shapes().corners.slice();
  for (let i = 0; i < 60; i++) engine.advance(1 / 60, 1);
  assert.ok(same(engine.shapes().corners, before));
});

test("the drawn surface of water reaches walls and corners", async () => {
  const engine = await openStiff({ ...scenes.water, bodies: [], heatPace: 0 });
  for (let i = 0; i < 600; i++) engine.advance(1 / 60, 1);
  const { corners } = engine.shapes().water!, [w, , d] = scenes.water.vessel;
  const level = (x: number, z: number) => { let top = -1; for (let i = 0; i < corners.length; i += 6) if (Math.abs(corners[i]! - x) < 0.002 + (x > 0 && x < w ? 0.02 : 0) && Math.abs(corners[i + 2]! - z) < 0.002 + (z > 0 && z < d ? 0.02 : 0)) top = Math.max(top, corners[i + 1]!); return top; };
  const middle = level(w / 2, d / 2);
  assert.ok(middle > 0.25);
  for (const [x, z] of [[0, 0], [w, 0], [0, d], [w, d], [0, d / 2], [w / 2, 0]] as const) assert.ok(Math.abs(level(x, z) - middle) < 0.012, `level at ${x},${z}: ${level(x, z)}, in the middle ${middle}`);
});

test("water freezes at once, and new water grows onto the ice", async () => {
  const engine = await openStiff(scenes.water), kilograms = () => { const [ice, water] = /лёд ([\d,]+) кг · вода ([\d,]+)/.exec(engine.note()!)!.slice(1).map((v) => Number(v.replace(",", "."))); return { ice: ice!, water: water! }; };
  for (let i = 0; i < 60; i++) engine.advance(1 / 60, 1);
  const before = kilograms();
  engine.use(scenes.water.tools.find((t) => "freeze" in t)!);
  const frozen = kilograms();
  assert.ok(frozen.water < 0.2 && Math.abs(frozen.ice - before.ice - before.water) < 1, `${JSON.stringify(before)} -> ${JSON.stringify(frozen)}`);
  engine.use(scenes.water.tools.find((t) => t.title.startsWith("Лить"))!);
  engine.aim([0.2, 0.3, 0.3], [0, -1, 0]);
  for (let i = 0; i < 300; i++) engine.advance(1 / 60, 1);
  engine.use(null);
  for (let i = 0; i < 300; i++) engine.advance(1 / 60, 1);
  assert.ok(kilograms().ice > frozen.ice + 0.5, `ice ${frozen.ice} -> ${kilograms().ice}`);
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
  const engine = await openStiff(scenes.rubber);
  assert.ok(Math.abs(engine.advance(0.05, 1e6) - 0.05) < 1e-5);
  assert.ok(engine.advance(1, 3) < 0.06, "respects the limit of steps");
});

test("melted ice stays in the vessel as water", async () => {
  const engine = await openStiff(scenes.melt), kilograms = () => [...engine.note()!.replace(/^.*?лёд/, "").matchAll(/[\d,]+/g)].map((m) => Number(m[0].replace(",", ".")));
  const before = kilograms().reduce((a, b) => a + b);
  for (let i = 0; i < 9600; i++) engine.advance(1 / 60, 1);  // warmth has to cross the ice, so the last of it takes long
  const [solid, liquid, steam = 0] = kilograms();
  assert.ok(solid! < 1, `ice left ${solid}`);
  assert.ok(liquid! > 0.83 * before, `water ${liquid} of ${before}, steam ${steam}`);
  assert.ok(Math.abs(solid! + liquid! + steam - before) < 0.02 * before, `nothing is lost: ${solid} + ${liquid} + ${steam} of ${before}`);
});

test("ice melts in warm water", async () => {
  const engine = await openStiff(scenes.water), ice = () => Number(/лёд ([\d,]+)/.exec(engine.note()!)![1]!.replace(",", ".")), start = ice();
  for (let i = 0; i < 1800; i++) engine.advance(1 / 60, 1);
  assert.ok(ice() < start * 0.6, `${start} -> ${ice()} kg in 30 s`);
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

test("a freeze after a thaw takes all the water every time", async () => {
  const engine = await openStiff(scenes.ice), tool = (word: string) => scenes.ice.tools.find((t) => t.title.startsWith(word))!;
  for (let round = 0; round < 3; round++) {
    engine.use(tool("Размор"));
    for (let i = 0; i < 700; i++) engine.advance(1 / 60, 1);
    engine.use(tool("Заморозить"));
    assert.match(engine.note()!, /вода 0,0 л/, `round ${round}: ${engine.note()}`);
  }
});

test("ice loses nothing when it breaks, in any scene", async () => {
  const engine = await openStiff(scenes.blow), all = () => { const [ice, water] = /лёд ([\d,]+) кг · вода ([\d,]+)/.exec(engine.note()!)!.slice(1).map((v) => Number(v.replace(",", "."))); return ice! + water!; };
  const before = all();
  engine.add({ stuff: steel, shape: { kind: "ball", radius: 0.1 }, centre: [0.62, 0.4, 0.8], velocity: [0, 0, -11] });
  for (let i = 0; i < 200; i++) engine.advance(1 / 60, 1);
  assert.ok(Math.abs(all() - before) < 0.4, `${before} -> ${all()}`);
});

test("two mirrors face to face open windows in windows, each eye thrown back by its plane", async () => {
  const engine = await openStiff({ ...scenes.corridor, bodies: scenes.corridor.bodies.slice(0, 2) });
  const { silver, mirrors } = silvered(engine.shapes().corners, engine.stuffs());
  assert.equal(mirrors.length, 4, "each of two panes has two sides");
  const all = regions({ position: [0.9, 0.4, 0.6], right: [0, 0, 1], up: [0, 1, 0], forward: [1, 0, 0] }, [1, 1], silver, mirrors, 1e6, { most: 100, least: 10 });
  assert.ok(Math.max(...all.map((r) => r.depth)) > 8, "a corridor");
  const [first, second] = [all[1]!, all[2]!];
  assert.ok(Math.abs(first.seat.position[0] - (2 * 1.676 - 0.9)) < 1e-3, `eye behind the first mirror: ${first.seat.position[0]}`);
  assert.ok(Math.abs(second.seat.position[0] - (2 * 0.124 - first.seat.position[0])) < 1e-3, "and thrown back again by the second");
});

test("a board on rubber carries a heavy cube, and all of it stays put", async () => {
  const engine = await openStiff(scenes.rubber);
  const lowest = () => {  // of the board and of the cube: the first and the second body
    const { corners } = engine.shapes(), low = [9, 9], side = [0, 0];
    for (let i = 0; i < 72 * cornerSize; i += cornerSize) { const k = i < 36 * cornerSize ? 0 : 1; low[k] = Math.min(low[k]!, corners[i + 1]!); side[k] = Math.max(side[k]!, Math.abs(corners[i + 2]! - 0.45)); }
    return { low, side };
  };
  for (let i = 0; i < 600; i++) engine.advance(1 / 60, 1);
  const { low, side } = lowest(), [board, cube] = low[0]! < low[1]! ? low : [low[1], low[0]];
  assert.ok(board! > 0.57, `the board lies on the column: ${board}`);
  assert.ok(cube! - board! > 0.045, `the cube stands on the board, 5 cm thick: ${cube! - board!}`);
  assert.ok(Math.max(...side) < 0.13, `nothing slid aside: ${side}`);
});

test("a campfire takes fire from a burner, burns alone, and water puts it out without throwing the coals about", async () => {
  const engine = await openStiff(scenes.fire), [burner, water] = scenes.fire.tools!;
  const run = (seconds: number) => { let watts = 0; for (let i = 0; i < seconds * 60; i++) { engine.advance(1 / 60, 1); watts = engine.shapes().fire![3]; } return watts; };
  engine.use(burner!);
  engine.aim([0.31, 0.045, 0.41], [0, 0, -1]);
  run(8);
  engine.use(null);
  const alone = run(20);
  assert.ok(alone > 1000 && alone < 60000, `burns by itself: ${alone} W`);
  engine.use(water!);
  engine.aim([0.31, 0.15, 0.31], [0, -1, 0]);
  run(40);
  let top = 0;
  const { corners, fire } = engine.shapes();
  for (let i = 1; i < corners.length; i += cornerSize) top = Math.max(top, corners[i]!);
  assert.ok(fire![3] < alone / 3, `water beats the fire down: ${fire![3]} W of ${alone}`);
  assert.ok(top < 0.6, `nothing flies up: ${top}`);
});
