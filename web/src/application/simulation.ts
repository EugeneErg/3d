import type { Body, Scene } from "../domain/scene.ts";
import type { MatterEngine, Pieces, Stopwatch } from "./ports.ts";

/** Runs a scene in step with the wall clock, slowing time down when the device cannot keep up. */
export class Simulation {
  private readonly engine: MatterEngine;
  private readonly clock: Stopwatch;
  private readonly budget: number;
  private stepsPerSlice = 8;
  /** Simulated seconds per real second, smoothed. */
  pace = 1;

  constructor(engine: MatterEngine, clock: Stopwatch, budgetMs = 24) {
    this.engine = engine;
    this.clock = clock;
    this.budget = budgetMs;
  }

  load(scene: Scene): void {
    this.engine.open(scene);
    for (const body of scene.bodies) this.engine.add(body);
  }

  throw(body: Body): boolean {
    return this.engine.add(body);
  }

  tick(elapsed: number): void {
    const wanted = Math.min(elapsed, 1 / 20), start = this.clock.now();
    let done = 0;
    while (wanted - done > 1e-6 && this.clock.now() - start < this.budget)
      done += this.engine.advance(wanted - done, this.stepsPerSlice);
    if (elapsed > 0) this.pace += (done / elapsed - this.pace) * 0.1;
  }

  pieces(): Pieces {
    return this.engine.pieces();
  }
}
