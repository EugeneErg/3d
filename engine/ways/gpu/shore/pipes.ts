import type { Maker } from "../../../device/build";
import record from "../../../body/body.wgsl";
import { COMMON } from "../pipes";
import foot from "../foot.wgsl";
import hull from "../hull.wgsl";
import nudge from "../nudge.wgsl";
import rubbed from "../rubbed.wgsl";
import enter from "./enter.wgsl";
import lean from "./lean.wgsl";
import out from "./out.wgsl";
import row from "./row.wgsl";
import rub from "./rub.wgsl";
import shore from "./shore.wgsl";
import stand from "./stand.wgsl";
import take from "./take.wgsl";
import wipe from "./wipe.wgsl";

/** Программы берега. Полки 2, 4, 5 и 6 у выпуска воды (out) – части тел, места частиц, грани и швы; у остальных 4 – давление, 5 – трение, 6 – накопитель. */
export class ShorePipes {
  readonly layout: GPUBindGroupLayout;
  readonly enter; readonly wipe; readonly row; readonly stand; readonly lean; readonly rub; readonly take; readonly out;
  constructor(gpu: GPUDevice, maker: Maker) {
    this.layout = gpu.createBindGroupLayout({ entries: Array.from({ length: 9 }, (_, binding) => ({ binding, visibility: GPUShaderStage.COMPUTE, buffer: { type: binding ? "storage" as const : "uniform" as const } })) });
    const layout = gpu.createPipelineLayout({ bindGroupLayouts: [this.layout] }), room = "@group(0) @binding(8) var<storage, read_write> room: array<vec4f>;\n", rubs = "@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;\n";
    const make = (name: string, code: string) => maker(`берег: ${name}`, { label: name, layout, compute: { module: gpu.createShaderModule({ label: name, code: COMMON + record + hull + shore + room + code }) } });
    this.enter = make("место", enter); this.wipe = make("забыть", wipe); this.row = make("строка", row); this.stand = make("грани", foot + stand);
    this.lean = make("нажим", foot + nudge + lean); this.rub = make("трение", foot + rubs + rubbed + rub); this.take = make("ход", take); this.out = make("наружу", out);
  }
}
