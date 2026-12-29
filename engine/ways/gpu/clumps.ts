import { BODIES } from "../../world/records";
import wipe from "./wipe.wgsl";
import link from "./link.wgsl";
import clash from "./clash.wgsl";
import bear from "./bear.wgsl";
import muster from "./muster.wgsl";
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
import nudge from "./nudge.wgsl";
import heed from "./heed.wgsl";
import sway from "./sway.wgsl";
import part from "./part.wgsl";
import shove from "./shove.wgsl";
import travel from "./travel.wgsl";

/** Память касаний, чисел: на клетку – цепкость стенки и первая частица, на частицу – касание; список касающихся. */
export const touches = (nodes: number, parts: number) => nodes * 2 + parts * 16 + 1;
/** Сколько пачек нужно, чтобы обойти таблицу кусков. */
const TABLE = Math.ceil((BODIES + 1) / 64), ROUNDS = 12;
const shelf = "@group(0) @binding(1) var<storage, read_write> place: array<vec4f>;\n@group(0) @binding(8) var<storage, read_write> room: array<vec4f>;\n";
type Make = (name: string, code: string, constants?: Record<string, number>) => GPUComputePipeline;
type Run = (pipe: GPUComputePipeline, ...n: number[]) => void;

/** Что обходит программа: клетки, частицы, таблицу кусков или только касающиеся частицы; one – одна пачка, она считает остальные. */
type Over = "cells" | "parts" | "table" | "touching" | "one";
/** Куски: то, что держит форму, едет целиком. Что именно держит форму, решает закон (laws/matter), здесь – только движение. */
export class Clumps {
  private readonly steps: { pipe: GPUComputePipeline; over: Over }[];
  constructor(make: Make) {
    const step = (over: Over, name: string, code: string, base = shelf, constants?: Record<string, number>) => ({ pipe: make(name, base + hull + clump + code, constants), over });
    const label_ = (task: number) => step("cells", "label", label, shelf, { task }), round = [step("touching", "bear", bear), step("table", "meet", meet)];
    this.stamp = make("stamp", shelf + hull + foot + stamp); this.mould = make("mould", hull + rim + mould); this.brace = make("brace", hull + rim + brace);
    this.lean = make("lean", shelf + hull + foot + nudge + lean); this.heed = make("heed", hull + heed); this.sway = make("sway", hull + rim + sway); this.part = make("part", hull + rim + part);
    this.shove = make("shove", shelf + hull + clump + shove);
    this.steps = [label_(0), step("table", "wipe", wipe), ...[0, 1, 2, 3].map(task => step("parts", "sort", sort, shelf, { task })), ...[1, 2, 3, 4].map(label_),
      step("parts", "link", link), step("parts", "face", face), step("parts", "heft", heft), step("table", "bulk", bulk),
      // Касания: со стенками и друг с другом, потом общие круги толчков.
      step("parts", "probe", probe, travel, { task: 0 }), step("parts", "clash", clash), { pipe: make("muster", muster), over: "one" as const }, step("touching", "bear", bear, shelf, { start: 1 }), step("table", "meet", meet), ...Array.from({ length: ROUNDS }, () => round).flat(),
      step("table", "meet", meet, shelf, { last: 1 }), step("parts", "probe", probe, travel, { task: 1 }), step("parts", "carry", carry, travel)];
  }
  /** Перед трением: сколько места на гранях занял кусок; там сетка движется с ним. */
  readonly stamp: GPUComputePipeline; readonly mould: GPUComputePipeline;
  /** Перед решением давления: сквозь кусок не течёт. */
  readonly brace: GPUComputePipeline;
  /** Внутри решения: давление толкает кусок, он отвечает целиком, его грани сдвигаются. */
  readonly lean: GPUComputePipeline; readonly heed: GPUComputePipeline; readonly sway: GPUComputePipeline;
  /** После решения: вода и кусок снова врозь. */
  readonly part: GPUComputePipeline;
  /** Что дало давление, получают частицы. Без жидкости давления нет. */
  readonly shove: GPUComputePipeline;
  static readonly table = TABLE;
  /** sized – запуск по списку, длину которого посчитала сама видеокарта; aside – программа, которая его длину и пишет. */
  move(run: Run, sized: (pipe: GPUComputePipeline) => void, aside: (pipe: GPUComputePipeline) => void, all: readonly number[], crowd: number): void {
    const wide = { cells: all, parts: [crowd], table: [TABLE] };
    for (const { pipe, over } of this.steps) if (over === "touching") sized(pipe); else if (over === "one") aside(pipe); else run(pipe, ...wide[over]);
  }
}
