import { BODIES, CELL, MIX, PAGE, PILE, ROW, WIDTH } from "../../world/records";
import type { World } from "../../world/world";
import { TALLY_BYTES } from "./census";
import { filling } from "./filling";
import { ROWS } from "./parcel";
import { PASSPORT_BYTES } from "./passport";
import { Strand } from "./strand";

/** Счёт сверки: мест, кроме «снаружи», и чисел на место. */
export const HOMES = 5, SLOTS = 9;
type Task = "spill" | "strand" | "space" | "speed" | "room" | "need" | "step" | "nudge" | "sway" | "brace" | "spread" | "count" | "gas" | "grit" | "slab" | "rub" | "layers" | "cells" | "berth" | "wind" | "slide" | "convey" | "chart" | "speedTiles" | "roomTiles" | "audit" | "census";

/** Память одной сцены на видеокарте: полки, чем они заполнены вначале и какой программе какие восемь нужны. О порядке счёта не знает. */
export class Memory {
  readonly world: GPUBuffer;
  /** Частицы: место, движение, смесь. */
  readonly place: GPUBuffer; readonly motion: GPUBuffer; readonly mixes: GPUBuffer;
  /** Клетки: стенка, количество газа, место под пузырями; скорость на гранях и наполненность; смеси – тело, плёнка, крупинки; температура. */
  readonly room: GPUBuffer; readonly flow: GPUBuffer; readonly store: GPUBuffer; readonly seen: GPUBuffer; /** Тонкий слой, см. lay. */ readonly sheet: GPUBuffer;
  /** Ветер на гранях; давление ветра, плотность, место и отток газа. */
  readonly wind: GPUBuffer; readonly lift: GPUBuffer;
  /** Какие тела стоят в клетке и на её гранях; за клетками – таблица тел, см. hull.wgsl. */
  readonly clump: GPUBuffer;
  /** Сколько пачек запускать – считает сама видеокарта. */
  readonly work: GPUBuffer; readonly sums: GPUBuffer; /** Перепись, см. census. */ readonly counted: GPUBuffer;
  /** Черновики шага: накопитель от частиц, скорость до шага и вид клетки, давление. */
  readonly book: GPUBuffer; readonly pile: GPUBuffer; readonly before: GPUBuffer; readonly press: GPUBuffer;
  /** Что стирается перед каждым шагом. */
  readonly boards: GPUBuffer[];
  /** Струя из крана: кто в ней за кем. */
  readonly strand: Strand;
  readonly tasks: Record<Task, GPUBindGroup>;
  readonly nodes: number;
  /** Страниц книги на клетку: вторая – для твёрдого. */
  readonly homes: number;
  private readonly owned: GPUBuffer[] = [];

  /** bodies – бывает ли здесь твёрдое. */
  constructor(gpu: GPUDevice, layout: GPUBindGroupLayout, world: World, bodies: boolean) {
    const { cells, capacity } = world, nodes = this.nodes = (cells[0] + 1) * (cells[1] + 1) * (cells[2] + 1);
    this.homes = bodies ? 2 : 1;
    const storage = GPUBufferUsage.STORAGE | GPUBufferUsage.COPY_DST | GPUBufferUsage.COPY_SRC;
    const make = (bytes: number, usage: number = storage) => { const b = gpu.createBuffer({ size: bytes, usage }); this.owned.push(b); return b; };
    this.world = make(PASSPORT_BYTES, GPUBufferUsage.UNIFORM | GPUBufferUsage.COPY_DST);
    const place = this.place = make(capacity * 16), motion = this.motion = make(capacity * ROWS * 4), mixes = this.mixes = make(capacity * MIX * 4);
    const room = this.room = make(nodes * 16), flow = this.flow = make(nodes * 16), store = this.store = make(nodes * CELL * 4), seen = this.seen = make(nodes * 16), sheet = this.sheet = make(nodes * 8), slab = make(nodes * 16);
    const book = this.book = make(nodes * PAGE * this.homes * 4), pile = this.pile = make(nodes * PILE * 4), before = this.before = make(nodes * 16), ease = make(nodes * 16), press = this.press = make(nodes * 4), squeeze = make(nodes * 4);
    const wind = this.wind = make(nodes * 16), gale = make(nodes * 16), lift = this.lift = make(nodes * 16);
    const clump = this.clump = make((nodes * WIDTH + (BODIES + 1) * ROW) * 4);
    const list = make(Math.ceil(cells[0] / 8) * Math.ceil(cells[1] / 4) * Math.ceil(cells[2] / 4) * 8), work = this.work = make(24, storage | GPUBufferUsage.INDIRECT), sums = this.sums = make(HOMES * SLOTS * 4), counted = this.counted = make(TALLY_BYTES);
    this.boards = [book, pile]; const strand = this.strand = new Strand(gpu, make, capacity);
    const { places, body, feel } = filling(world);
    gpu.queue.writeBuffer(room, 0, places); gpu.queue.writeBuffer(store, 0, body); gpu.queue.writeBuffer(seen, 0, feel);
    // Кому какие восемь полок нужны. Порядок – номера привязок в программах.
    const task = (...b: GPUBuffer[]) => gpu.createBindGroup({ layout, entries: [this.world, ...b].map((buffer, binding) => ({ binding, resource: { buffer } })) });
    this.tasks = {
      spill: task(place, motion, strand.beads, flow, before, mixes, strand.list, room), strand: task(place, motion, strand.beads, strand.rows, before, mixes, strand.list, room),
      space: task(place, motion, make((nodes + capacity * 4) * 4), flow, before, mixes, sheet, room),
      speed: task(place, motion, clump, flow, before, ease, press, room), room: task(place, motion, clump, flow, before, ease, squeeze, room), need: task(place, motion, pile, flow, before, ease, squeeze, room),
      step: task(place, motion, seen, flow, before, mixes, press, room), nudge: task(place, motion, seen, flow, before, mixes, squeeze, room),
      sway: task(place, motion, clump, flow, before, press, seen, room), brace: task(place, motion, clump, flow, before, ease, seen, room),
      spread: task(place, motion, pile, flow, before, mixes, press, room), count: task(place, motion, book, flow, before, mixes, press, room),
      slab: task(place, slab, pile, flow, before, mixes, sheet, room),
      grit: task(book, seen, make(nodes * 64), flow, before, ease, press, gale),
      gas: task(book, seen, pile, flow, before, ease, press, room), rub: task(book, seen, clump, flow, before, ease, press, gale), layers: task(list, seen, clump, flow, before, ease, press, gale), cells: task(book, seen, pile, flow, before, store, press, room),
      berth: task(book, seen, pile, flow, before, store, lift, room), wind: task(wind, seen, pile, flow, before, gale, lift, room),
      slide: task(place, motion, pile, wind, before, gale, press, room), convey: task(book, seen, gale, wind, before, store, lift, room),
      chart: task(list, work, pile, flow, before, ease, press, room),
      speedTiles: task(list, motion, pile, flow, before, ease, press, room), roomTiles: task(list, motion, pile, flow, before, ease, squeeze, room),
      census: task(place, motion, counted, mixes, before, store, press, room), audit: task(list, motion, sums, mixes, before, store, press, room),
    };
  }

  free(): void { for (const b of this.owned) b.destroy(); }
}
