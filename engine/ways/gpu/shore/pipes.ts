import type { Maker } from "../../../device/build";
import record from "../../../body/body.wgsl";
import { DRIVES, HEAD, JOLT } from "../bodies/store";
import { COMMON } from "../pipes";
import foot from "../foot.wgsl";
import hull from "../hull.wgsl";
import nudge from "../nudge.wgsl";
import rubbed from "../rubbed.wgsl";
import enter from "./enter.wgsl";
import lay from "./lay.wgsl";
import lean from "./lean.wgsl";
import out from "./out.wgsl";
import prop from "./prop.wgsl";
import row from "./row.wgsl";
import rub from "./rub.wgsl";
import shore from "./shore.wgsl";
import sound from "./sound.wgsl";
import stand from "./stand.wgsl";
import take from "./take.wgsl";
import wipe from "./wipe.wgsl";

/** Программы берега. На четвёртой полке у расстановки точек – сколько пачек запускать, у толчка – счета мира тел (crowd), у выпуска воды – места частиц, у остальных – давление. */
export class ShorePipes {
  readonly layout: GPUBindGroupLayout;
  readonly lay; readonly sound; readonly enter; readonly wipe; readonly row; readonly stand; readonly lean; readonly rub; readonly take; readonly prop; readonly out;
  constructor(gpu: GPUDevice, maker: Maker) {
    this.layout = gpu.createBindGroupLayout({ entries: Array.from({ length: 9 }, (_, binding) => ({ binding, visibility: GPUShaderStage.COMPUTE, buffer: { type: binding ? "storage" as const : "uniform" as const } })) });
    const layout = gpu.createPipelineLayout({ bindGroupLayouts: [this.layout] }), room = "@group(0) @binding(8) var<storage, read_write> room: array<vec4f>;\n", rubs = "@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;\n";
    const make = (name: string, code: string, constants: Record<string, number> = {}) => maker(`берег: ${name}`, { label: name, layout, compute: { module: gpu.createShaderModule({ label: name, code: COMMON + record + hull + shore + room + code }), constants } });
    this.lay = make("точки", lay); this.sound = make("объём", sound); this.enter = make("место", enter); this.wipe = make("забыть", wipe); this.row = make("строка", row); this.stand = make("грани", foot + stand);
    this.lean = make("нажим", foot + nudge + lean); this.rub = make("трение", foot + rubs + rubbed + rub); this.take = make("толчок", take, { HEAD, JOLT, DRIVES }); this.prop = make("опора", prop); this.out = make("наружу", out);
  }
}
