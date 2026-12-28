import hull from "./hull.wgsl";
import rim from "./rim.wgsl";
import mould from "./mould.wgsl";
import clump from "./clump.wgsl";
import sort from "./sort.wgsl";
import label from "./label.wgsl";
import face from "./face.wgsl";
import heft from "./heft.wgsl";
import bulk from "./bulk.wgsl";
import probe from "./probe.wgsl";
import meet from "./meet.wgsl";
import carry from "./carry.wgsl";
import brace from "./brace.wgsl";
import stamp from "./stamp.wgsl";
import foot from "./foot.wgsl";
import lean from "./lean.wgsl";
import heed from "./heed.wgsl";
import sway from "./sway.wgsl";
import shove from "./shove.wgsl";
import travel from "./travel.wgsl";

/** Чисел на клетку для касаний: полка корня и цепкость стенки. */
export const TOUCH = 33 + 1;
const shelf = "@group(0) @binding(1) var<storage, read_write> place: array<vec4f>;\n@group(0) @binding(8) var<storage, read_write> room: array<vec4f>;\n";
type Make = (name: string, code: string, constants?: Record<string, number>) => GPUComputePipeline;
type Run = (pipe: GPUComputePipeline, ...n: number[]) => void;

/** Куски: то, что держит форму, едет целиком. Что именно держит форму, решает закон (laws/matter), здесь – только движение. */
export class Clumps {
  private readonly steps: { pipe: GPUComputePipeline; cells: boolean }[];
  constructor(make: Make) {
    const cells = (name: string, code: string, task?: number) => ({ pipe: make(name, shelf + hull + clump + code, task === undefined ? undefined : { task }), cells: true });
    const parts = (name: string, code: string, base = shelf, task?: number) => ({ pipe: make(name, base + hull + clump + code, task === undefined ? undefined : { task }), cells: false });
    this.stamp = make("stamp", shelf + hull + foot + stamp); this.mould = make("mould", hull + rim + mould); this.brace = make("brace", hull + rim + brace);
    this.lean = make("lean", shelf + hull + foot + lean); this.heed = make("heed", hull + heed); this.sway = make("sway", hull + rim + sway);
    this.steps = [parts("shove", shove), cells("label", label, 0), parts("sort", sort), cells("label", label, 1), cells("label", label, 2), cells("label", label, 3),
      parts("face", face), parts("heft", heft), cells("bulk", bulk), parts("probe", probe, travel, 0), cells("meet", meet), parts("probe", probe, travel, 1), parts("carry", carry, travel)];
  }
  /** Перед трением: сколько места на гранях занял кусок; там сетка движется с ним. */
  readonly stamp: GPUComputePipeline; readonly mould: GPUComputePipeline;
  /** Перед решением давления: сквозь кусок не течёт. */
  readonly brace: GPUComputePipeline;
  /** Внутри решения: давление толкает кусок, он отвечает целиком, его грани сдвигаются. */
  readonly lean: GPUComputePipeline; readonly heed: GPUComputePipeline; readonly sway: GPUComputePipeline;
  move(run: Run, all: readonly number[], crowd: number): void { for (const { pipe, cells } of this.steps) run(pipe, ...(cells ? all : [crowd])); }
}
