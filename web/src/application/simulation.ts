import type { MatterEngine, Stopwatch } from "./ports.ts";

/** Runs a scene in step with the wall clock, slowing time down when the device cannot keep up. */
export class Simulation<Scene extends { readonly bodies: readonly Body[] }, Body> {
  private readonly engine: MatterEngine<Scene, Body>;
  private readonly clock: Stopwatch;
  private readonly budget: number;
  private readonly slice: number;
  /** Simulated seconds per real second, smoothed. */
  pace = 1;

  constructor(engine: MatterEngine<Scene, Body>, clock: Stopwatch, budgetMs = 24, stepsPerSlice = 8) {
    this.engine = engine;
    this.clock = clock;
    this.budget = budgetMs;
    this.slice = stepsPerSlice;
  }

  load(scene: Scene): void {
    this.engine.open(scene);
    for (const body of scene.bodies) this.engine.add(body);
    this.pace = 1;
  }

  tick(elapsed: number): void {
    const wanted = Math.min(elapsed, 1 / 20), start = this.clock.now();
    let done = 0;
    while (wanted - done > 1e-6 && this.clock.now() - start < this.budget)
      done += this.engine.advance(wanted - done, this.slice);
    if (elapsed > 0) this.pace += (done / elapsed - this.pace) * 0.1;
  }
}
