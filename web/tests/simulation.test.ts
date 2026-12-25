import assert from "node:assert/strict";
import { test } from "node:test";
import type { MatterEngine } from "../src/application/ports.ts";
import { Simulation } from "../src/application/simulation.ts";

interface Empty { readonly bodies: readonly never[] }

/** An engine that spends one millisecond per step of one millisecond. */
function fake(speed: number) {
  let now = 0, passed = 0;
  const engine: MatterEngine<Empty, never> = {
    open: () => {}, add: () => true, count: () => 0, pick: () => null,
    advance: (seconds, maxSteps) => {
      const done = Math.min(seconds, maxSteps * 1e-3);
      now += (done * 1000) / speed;
      passed += done;
      return done;
    },
  };
  return { engine, clock: { now: () => now }, passed: () => passed };
}

test("a fast device keeps real time", () => {
  const f = fake(100), s = new Simulation(f.engine, f.clock);
  s.load({ bodies: [] });
  for (let i = 0; i < 60; i++) s.tick(1 / 60);
  assert.ok(Math.abs(f.passed() - 1) < 1e-3);
});

test("a slow device slows time down instead of freezing", () => {
  const f = fake(0.2), s = new Simulation(f.engine, f.clock);
  const before = f.clock.now();
  s.tick(1 / 60);
  assert.ok(f.clock.now() - before < 24 + 8 / 0.2 + 1, "one frame stays near its budget");
  for (let i = 0; i < 60; i++) s.tick(1 / 60);
  assert.ok(s.pace < 1);
});
