import type { Maker } from "../../../device/build";
import hull from "../../../body/hull.wgsl";
import record from "../../../body/body.wgsl";
import blow from "../../../laws/blow.wgsl";
import crack from "../../../laws/crack.wgsl";
import pull from "../../../laws/pull.wgsl";
import bear from "./bear.wgsl";
import body from "./body.wgsl";
import count from "./count.wgsl";
import crowd from "./crowd.wgsl";
import fate from "./fate.wgsl";
import meet from "./meet.wgsl";
import one from "./one.wgsl";
import whole from "./whole.wgsl";
import move from "./move.wgsl";
import pairs from "./pairs.wgsl";
import sift from "./sift.wgsl";
import shelf from "./shelf.wgsl";
import dice from "../../../math/dice.wgsl";
import split from "./split.wgsl";
import sizes from "./sizes.wgsl";
import strain from "./strain.wgsl";

/** Сколько раз за шаг тела договариваются о толчках все вместе, сколько напоследок – только с неподвижным (Catto, 2024: последнее слово за тем, кто не уступит) и сколько потом, без возврата захода. */
export const ROUNDS = 12, LAST = 4, AFTER = 4;
const acts = pull + move + bear;

/** Программы для твёрдых тел. Три набора полок: движение и касания, излом, счёт работы; номера у полок везде одни. */
export class BodyPipes {
  readonly touching: GPUBindGroupLayout; readonly breaking: GPUBindGroupLayout; readonly counting: GPUBindGroupLayout;
  readonly pairs: GPUComputePipeline[]; readonly meet: GPUComputePipeline[]; readonly bear: GPUComputePipeline[]; readonly move: GPUComputePipeline[]; readonly whole; readonly count: GPUComputePipeline[]; readonly sift; readonly strain; readonly split;
  constructor(gpu: GPUDevice, maker: Maker) {
    const shelves = (numbers: number[], fixed: number[] = []) => gpu.createBindGroupLayout({ entries: numbers.map(binding => ({ binding, visibility: GPUShaderStage.COMPUTE, buffer: { type: binding === 0 || binding === 9 ? "uniform" as const : fixed.includes(binding) ? "read-only-storage" as const : "storage" as const } })) });
    this.touching = shelves([0, 1, 2, 3, 4, 5, 6, 7, 8, 9], [2, 3]); this.breaking = shelves([0, 1, 2, 3, 4, 6, 8, 9, 10, 12]); this.counting = shelves([0, 4, 8, 11]);
    const make = (name: string, on: GPUBindGroupLayout, code: string, constants: Record<string, number> = {}) => maker(name, { label: name, layout: gpu.createPipelineLayout({ bindGroupLayouts: [on] }), compute: { module: gpu.createShaderModule({ code: sizes + record + crowd + body + code }), constants } });
    const touching = (name: string, code: string, constants?: Record<string, number>) => make(name, this.touching, shelf + code, constants), breaking = (name: string, code: string) => make(name, this.breaking, hull + fate + code);
    this.pairs = [0, 1, 2].map(again => touching("тела: пары", pairs, { again })); this.meet = [0, 1, 2].map(again => touching("тела: касания", blow + meet, { again }));
    this.bear = [0, 1, 2, 3].map(task => touching("тела: толчки", acts + one, { task, over: 0 })); this.move = [0, 1, 2, 3].map(task => touching("тела: ход", acts + one, { task, over: 1 })); this.whole = touching("тела: шаг", acts + whole, { ROUNDS, LAST, AFTER });
    this.count = [0, 1, 2, 3, 4, 5, 6, 7].map(task => make("тела: счёт", this.counting, count, { task })); this.sift = breaking("тела: отбор", sift); this.strain = breaking("тела: прочность", crack + strain); this.split = breaking("тела: излом", crack + dice + split);
  }
}
