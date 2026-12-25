import assert from "node:assert/strict";
import { test } from "node:test";
import { hang } from "../src/domain/rope.ts";
import type { Vector } from "../src/domain/vector.ts";
import { add, scale } from "../src/domain/vector.ts";

const earth = { centre: [0, -6.371e6, 0] as Vector, pull: 9.81 * 6.371e6 ** 2 };
const small = { centre: [1, -0.2, 0.5] as Vector, pull: 20 };
const far = (a: Vector, b: Vector) => Math.hypot(...add(a, scale(b, -1)));

/** Every little piece must be in balance: the pulls of its neighbours and its weight add up to nothing. */
function imbalance(points: readonly Vector[], line: number, planet: typeof earth, ends: readonly [number, number]): number {
  let worst = 0, pull: Vector = scale(add(points[1]!, scale(points[0]!, -1)), ends[0] / far(points[1]!, points[0]!)), weight = 0;
  for (let i = 1; i + 1 < points.length; i++) {
    const h = far(points[i + 1]!, points[i - 1]!) / 2, to = add(planet.centre, scale(points[i]!, -1)), r = Math.hypot(...to);
    const g = scale(to, (planet.pull * line * h) / r ** 3);
    weight += Math.hypot(...g);
    // what the next piece must carry, against the direction it really has
    const next = add(pull, scale(g, -1)), dir = scale(add(points[i + 1]!, scale(points[i]!, -1)), 1 / far(points[i + 1]!, points[i]!));
    const along = next[0] * dir[0] + next[1] * dir[1] + next[2] * dir[2];
    worst = Math.max(worst, Math.hypot(...add(next, scale(dir, -along))));
    pull = next;
  }
  return worst / weight;
}

for (const [name, planet, from, to, length] of [
  ["level ends", earth, [0.2, 1, 0.5], [1.8, 1, 0.5], 2.1],
  ["one end higher and farther", earth, [0.2, 0.6, 0.2], [1.8, 1.3, 0.9], 2.4],
  ["almost taut", earth, [0.2, 1, 0.5], [1.8, 1.1, 0.5], 1.61],
  ["round a small planet", small, [0.2, 1, 0.5], [1.8, 0.9, 0.5], 1.75],
] as const)
  test(`rope, ${name}: right ends, right length, every piece in balance`, () => {
    const h = hang({ from, to, length, line: 0.2 }, planet, 2000)!;
    assert.ok(far(h.points[0]!, from) < 1e-6 && far(h.points.at(-1)!, to) < 1e-5, `ends ${far(h.points.at(-1)!, to)}`);
    let sum = 0;
    for (let i = 1; i < h.points.length; i++) sum += far(h.points[i]!, h.points[i - 1]!);
    assert.ok(Math.abs(sum / length - 1) < 1e-4, `length ${sum}`);
    const off = imbalance(h.points, 0.2, planet, h.tension);
    assert.ok(off < 0.004, `imbalance ${off}`);
  });

test("a rope too long for a small planet has no hanging shape", () => {
  assert.equal(hang({ from: [0.2, 0.9, 0.5], to: [1.9, 0.7, 0.5], length: 2, line: 0.2 }, { centre: [1, 0.3, 0.5], pull: 2 }), null);
});
