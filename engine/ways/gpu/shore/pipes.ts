import type { Maker } from "../../../device/build";
import record from "../../../body/body.wgsl";
import { COMMON } from "../pipes";
import foot from "../foot.wgsl";
import hull from "../hull.wgsl";
import nudge from "../nudge.wgsl";
import rubbed from "../rubbed.wgsl";
import mark from "./mark.wgsl";
import ride from "./ride.wgsl";
import strays from "./strays.wgsl";
import told from "./told.wgsl";
import stream from "../stream.wgsl";
import enter from "./enter.wgsl";
import lean from "./lean.wgsl";
import book from "../book.wgsl";
import mote from "./mote.wgsl";
import bump from "./bump.wgsl";
import inside from "../inside.wgsl";
import out from "./out.wgsl";
import stop from "./stop.wgsl";
import row from "./row.wgsl";
import rub from "./rub.wgsl";
import shore from "./shore.wgsl";
import stand from "./stand.wgsl";
import take from "./take.wgsl";
import wipe from "./wipe.wgsl";

/** Программы берега. Полки 2–6 у каждого дела свои: у берега – смеси, строки тел, давление, трение, накопитель; у того, кто ищет ей выход (out), – части тел, строки, места частиц, грани, швы и выходы; у того, кто выпускает (stop), – смеси, строки, места, движение, наполненность и выходы; у мелочи – смеси (не нужны), строки тел, скорость и плотность жидкости, книга; у частиц тепла – смеси, места, движение и рассказ процессору. */
export class ShorePipes {
  readonly layout: GPUBindGroupLayout;
  readonly enter; readonly wipe; readonly row; readonly stand; readonly lean; readonly rub; readonly take; readonly out; readonly stop; readonly bump; readonly ride; readonly strays; readonly mote;
  constructor(gpu: GPUDevice, maker: Maker) {
    this.layout = gpu.createBindGroupLayout({ entries: Array.from({ length: 9 }, (_, binding) => ({ binding, visibility: GPUShaderStage.COMPUTE, buffer: { type: binding ? "storage" as const : "uniform" as const } })) });
    const layout = gpu.createPipelineLayout({ bindGroupLayouts: [this.layout] }), room = "@group(0) @binding(8) var<storage, read_write> room: array<vec4f>;\n", rubs = "@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;\n";
    const make = (name: string, code: string) => maker(`берег: ${name}`, { label: name, layout, compute: { module: gpu.createShaderModule({ label: name, code: COMMON + record + hull + shore + room + code }) } });
    this.enter = make("место", mark + enter); this.wipe = make("забыть", wipe); this.row = make("строка", row); this.stand = make("грани", mark + foot + stand);
    this.lean = make("нажим", mark + foot + nudge + lean); this.rub = make("трение", mark + foot + rubs + rubbed + rub); this.take = make("ход", take); this.out = make("выход", out); this.stop = make("наружу", "@group(0) @binding(2) var<storage, read_write> mixes: array<Mix>;\n" + foot + inside + stop); this.bump = make("толчки капель", bump);
    this.mote = make("мелочь", "@group(0) @binding(6) var<storage, read_write> book: array<atomic<i32>>;\n" + book + stream + mote);
    this.ride = make("тепло едет", told + ride); this.strays = make("застыли", told + strays);
  }
}
