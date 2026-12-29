import type { BodyPipes } from "./pipes";
import type { Shelves } from "./shelves";

/** Сколько раз за шаг тела договариваются о толчках все вместе, сколько напоследок – только с неподвижным (Catto, 2024: последнее слово за тем, кто не уступит) и сколько потом, без возврата захода. */
const ROUNDS = 12, LAST = 4, AFTER = 4;
/** За один поиск касаний тело делится пополам не больше стольких раз подряд: из одного – до 256 кусков. */
const SPLITS = 8;
/** С какого байта в works лежит, сколько пачек запускать, – порядок из count.wgsl. */
const ROUND = 0, TOUCHES = 16, STRAIN = 32, SPLIT = 48, PAIRS = 64;

/** Один поиск касаний и шаги после него: какие программы и в каком порядке. Сколько шагов и какой длины, решает bodies. */
export class Strokes {
  /** Которые из двух полок касаний сейчас новые. */
  private now = 0;
  private pass!: GPUComputePassEncoder;
  /** Сколько пачек нужно, чтобы обойти все тела. */
  private readonly all: number;

  constructor(private readonly pipes: BodyPipes, private readonly shelves: Shelves) { this.all = Math.ceil(shelves.slots / 64); }

  look(encoder: GPUCommandEncoder, steps: number): void {
    const { pipes: p } = this; this.now = 1 - this.now; this.pass = encoder.beginComputePass();
    this.find(0); this.weigh(() => this.run(p.sift));
    for (let s = 0; s < steps; s++) {
      if (s) this.again();
      this.run(p.move[0]!); this.agree(0, 1); this.agree(1, ROUNDS); this.agree(3, LAST); this.run(p.move[2]!); this.agree(2, AFTER);
    }
    this.pass.end();
  }
  /** Перепись: кто быстрее всех. */
  census(pass: GPUComputePassEncoder): void { this.pass = pass; this.touching(); this.run(this.pipes.move[3]!); }

  private touching(): void { this.pass.setBindGroup(0, this.shelves.touching[this.now]!); }
  private breaking(): void { this.pass.setBindGroup(0, this.shelves.breaking[this.now]!); }
  private run(pipe: GPUComputePipeline, packs = this.all): void { this.pass.setPipeline(pipe); this.pass.dispatchWorkgroups(packs); }
  /** Столько пачек, сколько насчитала сама видеокарта. */
  private due(pipe: GPUComputePipeline, from: number): void { this.pass.setPipeline(pipe); this.pass.dispatchWorkgroupsIndirect(this.shelves.works, from); }
  private count(task: number): void { this.pass.setBindGroup(0, this.shelves.counting[this.now]!); this.run(this.pipes.count[task]!, 1); }

  /** Кто с кем рядом и где они касаются. 0 – новый поиск, 1 – ещё раз, если что-то раскололось. */
  private find(again: 0 | 1): void {
    this.count(again); this.touching(); this.run(this.pipes.pairs[again]!); this.count(2 + again); this.touching(); this.due(this.pipes.meet[again]!, TOUCHES);
  }
  /** Уехал кто-то дальше, чем для него искали, – ищем заново. Обычно работы здесь нет: решает видеокарта. */
  private again(): void {
    this.count(6); this.touching(); this.due(this.pipes.pairs[2]!, PAIRS); this.count(7); this.touching(); this.due(this.pipes.meet[2]!, TOUCHES);
    this.weigh(() => this.due(this.pipes.sift, PAIRS));
  }
  /** Кто не выдержит, ломается до того, как решатель его остановит; касания осколков ищем сразу же. sift – отобрать, у кого считать прочность. */
  private weigh(sift: () => void): void {
    this.breaking(); sift(); this.count(4); this.breaking(); this.due(this.pipes.strain, STRAIN); this.count(5); this.breaking();
    for (let k = 0; k < SPLITS; k++) this.due(this.pipes.split, SPLIT);
    this.find(1);
  }
  /** Круги толчков: каждое касание предлагает, каждое тело складывает. task – см. bear.wgsl. */
  private agree(task: number, rounds: number): void { for (let k = 0; k < rounds; k++) { this.due(this.pipes.bear[task]!, ROUND); this.run(this.pipes.move[1]!); } }
}
