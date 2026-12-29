import { build } from "../../../device/build";
import bear from "./bear.wgsl";
import pull from "../../../laws/pull.wgsl";
import record from "../../../body/body.wgsl";
import body from "./body.wgsl";
import meet from "./meet.wgsl";
import move from "./move.wgsl";
import pairs from "./pairs.wgsl";

/** Программы для твёрдых тел. Полки у всех одни, см. body.wgsl рядом. */
export class BodyPipes {
  readonly layout: GPUBindGroupLayout;
  readonly pairs; readonly meet; readonly bear: GPUComputePipeline[]; readonly move: GPUComputePipeline[];
  constructor(gpu: GPUDevice) {
    this.layout = gpu.createBindGroupLayout({ entries: Array.from({ length: 9 }, (_, binding) => ({ binding, visibility: GPUShaderStage.COMPUTE, buffer: { type: binding === 0 ? "uniform" as const : binding === 2 || binding === 3 ? "read-only-storage" as const : "storage" as const } })) });
    const layout = gpu.createPipelineLayout({ bindGroupLayouts: [this.layout] });
    const make = (name: string, code: string, constants: Record<string, number> = {}) => build(gpu, name, () => gpu.createComputePipeline({ label: name, layout, compute: { module: gpu.createShaderModule({ code: pull + record + body + code }), constants } }));
    this.pairs = make("тела: пары", pairs); this.meet = make("тела: касания", meet);
    this.bear = [0, 1, 2].map(task => make("тела: толчки", bear, { task })); this.move = [0, 1, 2, 3].map(task => make("тела: ход", move, { task }));
  }
}
