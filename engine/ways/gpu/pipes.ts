import matter from "../../laws/matter.wgsl";
import pull from "../../laws/pull.wgsl";
import motion from "../../laws/motion.wgsl";
import gas from "../../laws/gas.wgsl";
import change from "../../laws/change.wgsl";
import boiling from "../../laws/boiling.wgsl";
import dice from "../../math/dice.wgsl";
import records from "../../world/records.wgsl";
import thread from "../../world/thread.wgsl";
import layout from "../../world/layout.wgsl";
import book from "./book.wgsl";
import cells from "./cells.wgsl";
import pockets from "./pockets.wgsl";
import grown from "./grown.wgsl";
import name from "./name.wgsl";
import unite from "./unite.wgsl";
import flatten from "./flatten.wgsl";
import enter from "./enter.wgsl";
import tally from "./tally.wgsl";
import even from "./even.wgsl";
import give from "./yield.wgsl";
import air from "./air.wgsl";
import pool from "./pool.wgsl";
import still from "./still.wgsl";
import berth from "./berth.wgsl";
import wind from "./wind.wgsl";
import drift from "./drift.wgsl";
import gust from "./gust.wgsl";
import steady from "./steady.wgsl";
import breeze from "./breeze.wgsl";
import strain from "./strain.wgsl";
import slack from "./ease.wgsl";
import blow from "./blow.wgsl";
import outrun from "./outrun.wgsl";
import convey from "./convey.wgsl";
import cloud from "./cloud.wgsl";
import count from "./count.wgsl";
import derive from "./derive.wgsl";
import trade from "./change.wgsl";
import dew from "./dew.wgsl";
import wall from "./wall.wgsl";
import airs from "./airs.wgsl";
import touches from "./touches.wgsl";
import boil from "./boil.wgsl";
import dry from "./dry.wgsl";
import take from "./take.wgsl";
import film from "./film.wgsl";
import lay from "./lay.wgsl";
import slab from "./slab.wgsl";
import heap from "./heap.wgsl";
import rise from "./rise.wgsl";
import slope from "./slope.wgsl";
import urge from "./urge.wgsl";
import level from "./level.wgsl";
import sole from "./sole.wgsl";
import whose from "./whose.wgsl";
import edging from "./edging.wgsl";
import swirl from "./swirl.wgsl";
import sides from "./sides.wgsl";
import grit from "./grit.wgsl";
import grind from "./grind.wgsl";
import layers from "./layers.wgsl";
import drag from "./drag.wgsl";
import shear from "./shear.wgsl";
import drawn from "./drawn.wgsl";
import haul from "./haul.wgsl";
import ties from "./ties.wgsl";
import tug from "./tug.wgsl";
import edges from "./edges.wgsl";
import inflow from "./inflow.wgsl";
import ready from "./ready.wgsl";
import weigh from "./weigh.wgsl";
import answer from "./answer.wgsl";
import spread from "./spread.wgsl";
import tiles from "./tiles.wgsl";
import reset from "./reset.wgsl";
import chart from "./chart.wgsl";
import scatter from "./scatter.wgsl";
import settle from "./settle.wgsl";
import relax from "./relax.wgsl";
import extend from "./extend.wgsl";
import inside from "./inside.wgsl";
import under from "./under.wgsl";
import push from "./push.wgsl";
import slide from "./slide.wgsl";
import gather from "./gather.wgsl";
import stream from "./stream.wgsl";
import strand from "./strand.wgsl";
import spill from "./spill.wgsl";
import bead from "./bead.wgsl";
import travel from "./travel.wgsl";
import hull from "./hull.wgsl";
import crowd from "./crowd.wgsl";
import shift from "./shift.wgsl";
import space from "./space.wgsl";
import sift from "./sift.wgsl";
import audit from "./audit.wgsl";
import census from "./census.wgsl";
import { build } from "../../device/build";
import rim from "./rim.wgsl";
import mould from "./mould.wgsl";
import brace from "./brace.wgsl";
import heed from "./heed.wgsl";
import sway from "./sway.wgsl";
import part from "./part.wgsl";
/** Общее для всех программ, что знают мир. */
export const COMMON = records + dice + layout + pull + motion + gas + matter + change + boiling;

/** На сколько частей делится перенос газа за шаг: он бывает быстрее клетки за шаг. */
export const PARTS = 4;
/** Готовые программы видеокарты. Собираются один раз на все сцены. */
export class Pipes {
  readonly layout: GPUBindGroupLayout;
  readonly scatter; readonly settle; readonly level: GPUComputePipeline[]; readonly film; readonly lay; readonly heap; readonly rise: GPUComputePipeline[]; readonly slope; readonly urge; readonly swirl; /** Сыпучее: чьи зёрна; скорость, напряжения туда и обратно, ответ. */ readonly grind; readonly grit: GPUComputePipeline[]; readonly drag; readonly shear: GPUComputePipeline[]; readonly drawn; readonly edges; readonly inflow; readonly push; readonly extend: GPUComputePipeline[]; readonly slide; readonly gather; readonly crowd; readonly shift;
  /** Разметка объёмов газа и делёж газа внутри них. */
  readonly name; readonly unite; readonly flatten; readonly give; readonly tally; readonly grown; readonly even; readonly pool; readonly still;
  /** Газ: место и плотность, перенос скорости, давление, перенос вещества, туман. */
  readonly berth; readonly drift; readonly gust; /** Ветер там, где газ не считаем; ветер толкает воду. */ readonly steady; readonly breeze; readonly strain; readonly slack: GPUComputePipeline[]; readonly blow; readonly outrun; readonly convey; readonly cloud;
  readonly ready: GPUComputePipeline[]; readonly answer: GPUComputePipeline[];
  readonly weigh; readonly spread; readonly reset; readonly chart;
  /** Обмен пишет в книгу, книга применяет к клеткам (enter) и частицам (take). */
  readonly count; readonly derive; readonly trade; readonly enter; readonly take; /** Несмешивающиеся жидкости расходятся. */ readonly sift;
  readonly audit: GPUComputePipeline[]; readonly census; /** Струи: кто цепляется к нити у кромки; как едут. */ readonly spill: GPUComputePipeline[]; readonly strand: GPUComputePipeline[]; /** Частицы расходятся, если лежат теснее своего размера. */ readonly space: GPUComputePipeline[];
  /** Вода встречает тела. До трения и давления: где стоит тело, сетка движется с ним (mould) и поддаётся по его плотности (brace). Внутри решения: тело отвечает на толчок целиком (heed), его грани сдвигаются (sway). После: вода и тело снова врозь (part). */
  readonly mould; readonly brace; readonly heed; readonly sway; readonly part; /** Внутри поиска трения: слои говорят телу, как тянут (tug), тело выбирает ход (haul), его грани едут следом. */ readonly haul: GPUComputePipeline[]; readonly tug: GPUComputePipeline[];
  readonly gentle: GPUComputePipeline[];
  readonly relax: GPUComputePipeline[];

  constructor(gpu: GPUDevice) {
    this.layout = gpu.createBindGroupLayout({
      entries: Array.from({ length: 9 }, (_, binding) => ({
        binding, visibility: GPUShaderStage.COMPUTE, buffer: { type: binding ? "storage" as const : "uniform" as const },
      })),
    });
    const layoutAll = gpu.createPipelineLayout({ bindGroupLayouts: [this.layout] });
    const make = (label: string, text: string, constants?: Record<string, number>) => build(gpu, label, () => gpu.createComputePipeline({
      label, layout: layoutAll,
      compute: { module: gpu.createShaderModule({ label, code: COMMON + text }), entryPoint: "main", constants },
    }));
    // Полка книги у программ для частиц и пузырей третья, у программ для клеток первая.
    const line = (n: number) => `@group(0) @binding(${n}) var<storage, read_write> book: array<atomic<i32>>;\n${book}`;
    const board = pockets + line(1), cell = board + cells, grain = line(3);
    const shelf = `@group(0) @binding(1) var<storage, read_write> place: array<vec4f>;\n@group(0) @binding(6) var<storage, read_write> mixes: array<Mix>;\n`;
    this.scatter = make("scatter", scatter); this.settle = make("settle", settle);
    this.level = [0, 1].map(twice => make("level", level, { twice })); this.film = make("film", sole + film); const thin = slab + sole; this.lay = make("lay", thin + lay); this.heap = make("heap", thin + heap); this.rise = [0, 1].map(last => make("rise", thin + rise, { last })); this.slope = make("slope", thin + slope); this.urge = make("urge", thin + urge); this.grind = make("grind", line(1) + whose + grind); this.grit = [[0, 0], [1, 0], [0, 1], [1, 1], [2, 0]].map(([task, from_]) => make("grit", sides + grit, { task: task!, from_: from_! })); this.swirl = make("swirl", line(1) + whose + swirl); this.drag = make("drag", line(1) + hull + sides + layers + sole + whose + edging + drag); this.drawn = make("drawn", hull + sides + layers + drawn);
    this.shear = [0, 1, 2].flatMap(axis => [0, 1].map(colour => make("shear", tiles + hull + sides + layers + shear, { axis, colour }))); this.edges = make("edges", hull + sole + edges); this.inflow = make("inflow", inflow);
    this.push = make("push", push); this.extend = [1, 0].map(pieces => make("extend", hull + extend, { pieces })); this.slide = make("slide", slide); this.gather = make("gather", travel + inside + under + stream + thread + gather);
    const string = `@group(0) @binding(1) var<storage, read_write> place: array<vec4f>;\n${bead}${thread}`;
    this.spill = [0, 1, 2].map(task => make("spill", string + sole + spill, { task })); this.strand = Array.from({ length: 10 }, (_, task) => make("strand", string + strand, { task })); this.mould = make("mould", hull + rim + mould); this.brace = make("brace", hull + rim + brace); this.heed = make("heed", hull + heed); this.haul = [0, 1].map(task => make("haul", hull + ties + haul, { task })); this.tug = [0, 1].map(task => make("tug", tiles + hull + ties + sides + layers + tug, { task })); this.sway = make("sway", hull + rim + sway); this.part = make("part", hull + rim + part);
    this.crowd = make("crowd", hull + crowd); this.shift = make("shift", travel + inside + under + shift);
    this.space = [0, 1, 2, 3].map(task => make("space", travel + space, { task }));
    this.name = make("name", pockets + name); this.unite = make("unite", pockets + unite); this.flatten = make("flatten", pockets + flatten);
    this.give = make("yield", cell + air + give); this.tally = make("tally", cell + air + tally); this.grown = make("grown", cell + air + grown); this.even = make("even", pockets + even);
    this.berth = make("berth", cell + air + berth);
    this.drift = make("drift", wind + drift); this.gust = make("gust", wind + gust); this.steady = make("steady", wind + steady); this.breeze = make("breeze", wind + breeze); this.strain = make("strain", wind + strain);
    this.slack = [0, 1].map(colour => make("ease", wind + slack, { colour })); this.blow = make("blow", wind + blow); this.outrun = make("outrun", wind + outrun, { parts: PARTS });
    this.pool = make("pool", cell + pool); this.still = make("still", cell + still);
    this.convey = make("convey", line(1) + cells + convey, { parts: PARTS }); this.cloud = make("cloud", cell + cloud);
    this.enter = make("enter", cell + enter); this.derive = make("derive", cell + derive); this.trade = make("trade", cell + air + dew + wall + touches + airs + boil + dry + trade);
    this.count = make("count", grain + shelf + count); this.take = make("take", grain + shelf + take); this.sift = make("sift", grain + travel + `@group(0) @binding(6) var<storage, read_write> mixes: array<Mix>;\n${sift}`);
    this.audit = [0, 1].map(who => make("audit", cells + audit, { who }));
    this.census = make("census", census);
    const both = (n: string, text: string) => [0, 1].map(task => make(n, pockets + text, { task }));
    this.ready = both("ready", ready); this.answer = both("answer", tiles + answer);
    this.weigh = make("weigh", pockets + tiles + weigh); this.spread = make("spread", pockets + tiles + spread);
    this.reset = make("reset", reset); this.chart = make("chart", pockets + tiles + chart);
    const pair = (haste: number) => [0, 1].map(colour => make("relax", tiles + relax, { colour, haste }));
    this.gentle = pair(1.2); this.relax = pair(1.86);
  }
}
