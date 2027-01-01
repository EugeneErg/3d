import binary from "../../../build/lab.wasm";
import { GRANITE, STEEL } from "../../matter/substances";
import { type Lab as Plan, MIDDLE, stuffs, tests } from "../../world/lab";
import type { Play } from "../../world/scene";
import type { World } from "../../world/world";
import type { Crowd, Health, Way } from "../way";
import { type Machine, Sample } from "./sample";
import { type Laid, Shelf, wake } from "./shelf";

/** Что умеет программа испытаний, см. lab.cpp. */
interface Core extends Laid, Machine {
  open(x: number, z: number): void; paint(what: number, kind: number): void; add(kind: number, way: number, grain: number, pace: number, fast: number, x: number, z: number, dice: number): void;
  fall(dt: number): void; top(k: number): number; objects(): number; particles(): number;
}
/** Сколько миллисекунд кадра можно отдать счёту. */
const SHARE = 9;

/** Мир испытаний: образцы в машинах, у каждого своя кривая. Считает процессор, тем же законом, что и остальные сцены. */
export class Lab implements Way {
  count = 0; readonly full = false; readonly sight = { things: this }; samples: Sample[] = []; waits: Promise<void> | null;
  /** Сколько мс берёт счёт кадра: обычно и самое большее. */
  usual = 0; worst = 0;
  private readonly shelf: Shelf; private core: Core | null = null; private gone = false;
  constructor(gpu: GPUDevice, readonly plan: Plan, private readonly world: Pick<World, "kinds"> & Pick<Play, "reach">) {
    this.shelf = new Shelf(gpu); this.waits = wake<Core>(binary).then(core => { if (!this.gone) this.open(core); this.waits = null; });
  }
  private open(core: Core): void {
    const { plan: { way, kinds, dice } } = this, test = tests[way]!; core.open(MIDDLE, MIDDLE);
    [...stuffs, GRANITE, STEEL].forEach((m, what) => core.paint(what, this.world.kinds.indexOf(m)));
    this.samples = kinds.map((kind, k) => {
      const trial = test.trials[kind]!, off = (k - (kinds.length - 1) / 2) * test.apart; core.add(kind, way, trial.grain, trial.pace, trial.fast ?? 1, MIDDLE + (test.lies ? 0 : off), MIDDLE + (test.lies ? off : 0), dice); return new Sample(core, k, test, trial);
    });
    this.count = kinds.length; this.core = core; this.shelf.show(core, this.world.reach.low);
  }

  /** До какой высоты тянется самый высокий образец, м. */
  get tall(): number { const { core } = this; return core ? Math.max(...this.samples.map(s => core.top(s.k))) : 0; }
  get edition(): number { return this.shelf.edition; } get layout(): number { return this.shelf.edition; } get slots(): number { return this.shelf.slots; }
  get body(): GPUBuffer { return this.shelf.body; } get shape(): GPUBuffer { return this.shelf.shape; } get seams(): GPUBuffer { return this.shelf.seams; } get rests(): GPUBuffer { return this.shelf.rests; }

  frame(_: GPUCommandEncoder, part = 1): void {
    const { core } = this; if (!core) return; const dt = part / 60, from = performance.now(), running = this.samples.filter(s => !s.over).length;
    for (const s of this.samples) s.live(dt, SHARE / Math.max(1, running)); core.fall(dt);
    if (running) { const ms = performance.now() - from; this.worst = Math.max(this.worst, ms); this.usual = this.usual * 0.95 + ms * 0.05; }
    this.shelf.show(core, this.world.reach.low);
  }
  toss(): void { /* в машину ничего не бросают */ }
  async crowd(): Promise<Crowd> { return { objects: this.core?.objects() ?? 0, particles: this.core?.particles() ?? 0 }; }
  async health(): Promise<Health> { return { ...this.shelf.health(), gone: 0, lost: 0 }; }
  async save(): Promise<null> { return null; }
  load(): never { throw new Error("Этот мир повторяют по записи действий"); }
  free(): void { this.gone = true; this.core = null; this.shelf.free(); }
}
