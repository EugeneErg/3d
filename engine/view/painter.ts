import eye from "./eye.wgsl";
import world from "./world.wgsl";
import shade from "./shade.wgsl";
import look from "./look.wgsl";
import photons from "./photons.wgsl";
import nearest from "./nearest.wgsl";
import settle from "./settle.wgsl";
import skin from "./skin.wgsl";
import haze from "./haze.wgsl";
import fine from "./fine.wgsl";
import splat from "./splat.wgsl";
import crust from "./crust.wgsl";
import records from "../world/records.wgsl";
import { YARD } from "../world/records";
import light from "../laws/light.wgsl";
import { arrives, BURNS, FLOOR, SKY } from "../laws/light";
import { ALUMINIUM, GLASS } from "../matter/substances";
import type { Light } from "../matter/lights";
import { along, cross, dot, sub, unit, type Camera } from "../math/camera";
import type { Vec3 } from "../math/vector";
import type { Box, View } from "../world/scene";
import { densityOf, type World } from "../world/world";

/** Из чего бруски: цвет, доля зеркального блеска. */
const LOOKS: Record<Exclude<Box["kind"], "floor" | "glass">, [number, number, number, number]> = { wall: [0.80, 0.42, 0.20, 0], edge: [0.24, 0.44, 0.40, 0.1], metal: [...ALUMINIUM.tint, 0.35] };
/** Поверхность твёрдого вдвое мельче клеток физики: шаг частиц и есть полклетки. */
const FINE = 2, WET = 1, FIRM = 9, EYE_BYTES = 432, FIELD_BYTES = 64;
/** Лучей света на сторону карты. */
const RAYS = 512;
/** Раз во сколько кадров обновляется карта света. */
const LIGHT = 2;
/** Какая доля прошлого света остаётся на новом кадре: память глаза 0,1 с. */
const KEEPS = Math.exp(-LIGHT / 60 / 0.1);
const PICTURE = "rgba16float" as const;

/** Что художник берёт у физики. Только читает. */
export interface Model { memory: Record<"place" | "mixes" | "seen" | "flow" | "room" | "store" | "clump" | "shape", GPUBuffer>; freezes: boolean; windy: boolean }
/** Что ему нужно знать о сцене: сосуд, откуда смотреть и из чего она сделана. */
type Sight = View & Pick<World, "cells" | "size" | "kinds" | "pours" | "dust" | "lumps">;

/** Рисует мир. Только читает: места частиц берёт прямо из памяти видеокарты. */
export class Painter {
  private readonly look: GPURenderPipeline;
  private readonly eye: GPUBuffer;
  private readonly soft: GPUSampler;
  private boxes: GPUBuffer | null = null;
  /** Сколько непрозрачных брусков и сколько всего. */
  private counts = [0, 0];
  /** Карта света и всё, чем она делается. */
  private readonly photons: GPUComputePipeline[]; private readonly nearest: GPUComputePipeline[]; private readonly settle: GPUComputePipeline[];
  private readonly rays: GPUBuffer; private readonly first: GPUBuffer; private readonly lit: GPUTexture[];
  /** Сколько кадров подряд копится свет. С новой сценой – заново. */
  private beat = 0; private frames = 0; private stood = "";
  /** Чем светим и где он стоит, если это не небо. */
  lamp: { light: Light; at: Vec3 | null } | null = null;
  private scene: Sight | null = null;
  private skin: GPUTexture | null = null;
  private readonly skinPipe: GPUComputePipeline;
  private readonly field: GPUBuffer;
  private skinBind: GPUBindGroup | null = null;
  /** Туман по клеткам: сколько гасит метр и сколько света доходит. */
  private readonly hazePipe: GPUComputePipeline;
  private hazeBind: GPUBindGroup | null = null;
  private haze: GPUTexture | null = null;
  /** Поверхность по частицам: три программы для сцен, где есть только жидкость, и три – где есть и твёрдое. */
  private readonly finePipes: GPUComputePipeline[][]; private firm = false;
  private crust: GPUTexture; private heap: GPUBuffer | null = null; private near: GPUBuffer | null = null; private fineBinds: GPUBindGroup[] = [];
  private model: Model | null = null;
  /** Как налитое гасит свет, металл ли оно, его цвет и преломление. */
  private stuff: number[] = []; private dark = false; private looks: number[] = []; private firmBends = 1; private hazes = 0;

  constructor(private readonly gpu: GPUDevice, private readonly canvas: GPUCanvasContext, format: GPUTextureFormat) {
    const module = (code: string) => gpu.createShaderModule({ code: eye + light + code });
    const window = module(world + shade + look);
    this.look = gpu.createRenderPipeline({ layout: "auto", vertex: { module: window, entryPoint: "vs" }, fragment: { module: window, entryPoint: "fs", targets: [{ format }] } });
    const flight = module(world + shade + photons);
    this.photons = [0, 1].map(task => gpu.createComputePipeline({ layout: "auto", compute: { module: flight, constants: { task } } }));
    this.nearest = [0, 1].map(down => gpu.createComputePipeline({ layout: "auto", compute: { module: module(nearest), constants: { down } } }));
    this.settle = [0, 1].map(down => gpu.createComputePipeline({ layout: "auto", compute: { module: module(settle), constants: { keeps: KEEPS, down } } }));
    this.rays = gpu.createBuffer({ size: RAYS * RAYS * 48, usage: GPUBufferUsage.STORAGE | GPUBufferUsage.COPY_DST });
    this.first = gpu.createBuffer({ size: RAYS * RAYS * 20, usage: GPUBufferUsage.STORAGE });
    this.lit = [0, 1].map(() => gpu.createTexture({ size: [RAYS, RAYS, 2], format: PICTURE, usage: GPUTextureUsage.STORAGE_BINDING | GPUTextureUsage.TEXTURE_BINDING }));
    this.eye = gpu.createBuffer({ size: EYE_BYTES, usage: GPUBufferUsage.UNIFORM | GPUBufferUsage.COPY_DST });
    this.skinPipe = gpu.createComputePipeline({ layout: "auto", compute: { module: gpu.createShaderModule({ code: records + skin }) } });
    this.hazePipe = gpu.createComputePipeline({ layout: "auto", compute: { module: gpu.createShaderModule({ code: haze }) } });
    this.finePipes = [WET, WET + FIRM].map((SLOTS, freezes) => [[splat, 0], [splat, 1], [crust]].map(([code, task]) => gpu.createComputePipeline({ layout: "auto", compute: { module: gpu.createShaderModule({ code: records + fine + code }), constants: { SLOTS, freezes, ...(task === undefined ? {} : { task: task as number }) } } })));
    this.crust = this.grid([1, 1, 1]);
    this.field = gpu.createBuffer({ size: FIELD_BYTES, usage: GPUBufferUsage.UNIFORM | GPUBufferUsage.COPY_DST });
    this.soft = gpu.createSampler({ magFilter: "linear", minFilter: "linear" });
  }

  private grid(size: number[]): GPUTexture {
    return this.gpu.createTexture({ size, dimension: "3d", format: "rgba16float", usage: GPUTextureUsage.STORAGE_BINDING | GPUTextureUsage.TEXTURE_BINDING });
  }

  /** Заводит поверхность по частицам. */
  private refine(): void {
    const { gpu, field, model } = this, size = this.scene!.cells.map(c => c * FINE);
    this.crust.destroy(); this.crust = this.grid(size); this.heap?.destroy(); this.firm = model!.freezes;
    const [note, lay, lift] = this.finePipes[this.firm ? 1 : 0] as [GPUComputePipeline, GPUComputePipeline, GPUComputePipeline], [x, y, z] = this.scene!.cells;
    this.near?.destroy(); this.near = gpu.createBuffer({ size: x * y * z * YARD * 4, usage: GPUBufferUsage.STORAGE, mappedAtCreation: true });
    // Двойка – «было кадром раньше»: первый кадр очистит всё.
    const flags = new Int32Array(this.near.getMappedRange()); for (let i = 0; i < flags.length; i += YARD) flags[i] = 2; this.near.unmap();
    this.heap = gpu.createBuffer({ size: size[0]! * size[1]! * size[2]! * (WET + (this.firm ? FIRM : 0)) * 4, usage: GPUBufferUsage.STORAGE });
    const bind = (pipe: GPUComputePipeline, ...rest: GPUBindingResource[]) => gpu.createBindGroup({ layout: pipe.getBindGroupLayout(0), entries: [{ buffer: field }, { buffer: this.heap! }, { buffer: this.near! }, ...rest].map((resource, binding) => ({ binding, resource })) });
    const parts = [model!.memory.place, model!.memory.mixes, model!.memory.seen, model!.memory.room, model!.memory.shape].map(buffer => ({ buffer }));
    this.fineBinds = [bind(note, ...parts), bind(lay, ...parts), bind(lift, this.crust.createView())];
    this.skinBind = gpu.createBindGroup({
      layout: this.skinPipe.getBindGroupLayout(0),
      entries: [{ buffer: field }, { buffer: model!.memory.seen }, { buffer: model!.memory.room }, this.skin!.createView(), { buffer: model!.memory.clump }, { buffer: model!.memory.flow }, { buffer: this.near }].map((resource, binding) => ({ binding, resource })),
    });
  }

  show(scene: Sight, model: Model): void {
    this.beat = 0; this.stood = ""; this.model = model; this.heap?.destroy(); this.heap = null;
    const solid = scene.boxes.filter(b => b.kind !== "glass" && b.kind !== "floor"), panes = scene.boxes.filter(b => b.kind === "glass");
    const looks = (b: Box) => b.kind === "glass" || b.kind === "floor" ? [1, 1, 1, 0] : LOOKS[b.kind];
    const data = new Float32Array([...solid, ...panes].flatMap(b => [...b.min, GLASS.bends, ...b.max, looks(b)[3]!, ...looks(b), ...GLASS.absorbs, 0]));
    this.boxes?.destroy();
    this.boxes = this.gpu.createBuffer({ size: data.byteLength, usage: GPUBufferUsage.STORAGE | GPUBufferUsage.COPY_DST });
    this.gpu.queue.writeBuffer(this.boxes, 0, data);
    this.counts = [solid.length, solid.length + panes.length];
    this.scene = scene;
    const raw = new ArrayBuffer(32);
    new Uint32Array(raw).set(scene.cells); new Float32Array(raw).set([scene.size, scene.dust, densityOf(scene)], 3); new Uint32Array(raw).set([0, FINE], 6);
    this.gpu.queue.writeBuffer(this.field, 0, raw);
    this.skin?.destroy();
    this.skin = this.grid(scene.cells);
    this.haze?.destroy();
    this.haze = this.grid(scene.cells);
    this.hazeBind = this.gpu.createBindGroup({
      layout: this.hazePipe.getBindGroupLayout(0),
      entries: [{ buffer: this.field }, { buffer: model.memory.store }, { buffer: model.memory.room }, this.haze.createView()].map((resource, binding) => ({ binding, resource })),
    });
    const of = (f: (m: World["kinds"][number]) => number) => scene.kinds.reduce((s, m, k) => s + scene.pours[k]! * f(m), 0), rgb = (f: (m: World["kinds"][number]) => number[]) => [0, 1, 2].map(c => of(m => f(m)[c]!));
    // Преломление твёрдого следует из плотности: молекулы те же, стоят реже или теснее (Гладстон и Дейл, 1863).
    const metal = of(m => m.absorbs[0]) > 1e5, bends = of(m => m.bends), packed = 1 + (bends - 1) * of(m => m.packs / m.density);
    // Непрозрачно то, что гасит свет за миллиметр; металл – за миллионную долю метра. Стенки рисуются брусками, сюда они не попадают.
    const shine = Array.from({ length: 8 }, (_, k) => { const m = scene.kinds[k]; return m ? [...m.tint, m.absorbs[0] > 1e6 ? 2 : m.absorbs[0] > 1e3 ? 1 : 0] : [0, 0, 0, 0]; });
    this.stuff = [...rgb(m => m.absorbs), metal ? 1 : 0, ...rgb(m => m.tint), bends]; this.firmBends = packed; this.looks = shine.flat(); this.dark = metal || scene.lumps.some(k => shine[k]![3]! > 0); this.hazes = of(m => m.hazes);
  }

  /** Источник глазами сцены: куда до него, как он велик, какой кусок мира накрывает карта света. */
  private source(): { source: number[]; burn: Vec3 } {
    const { light: l, at } = this.lamp!, scene = this.scene!, block = scene.cells.map(c => c * scene.size) as Vec3, middle = block.map(v => v / 2) as Vec3;
    const from = at ? sub(at, middle) : l.way, away = at ? Math.hypot(...from) : l.away, to = unit(from), near = 1 / away;
    const side = unit(cross(to, Math.abs(to[1]) > 0.9 ? [1, 0, 0] : [0, 1, 0])), over = cross(side, to), { glow, above, dome, walls, burn } = arrives(l, away, Math.max(to[1], 0.05));
    let wide = 0;
    for (let k = 0; k < 8; k++) {
      const q = block.map((v, a) => (k >> a) & 1 ? v / 2 : -v / 2) as Vec3, r = Math.max(1 - dot(q, to) * near, 0.2);
      wide = Math.max(wide, Math.abs(dot(q, side)) / r, Math.abs(dot(q, over)) / r);
    }
    const tile = scene.distance > 1.5 ? 0.25 : 0.05, ground = scene.boxes.find(b => b.kind === "floor")!.max[1];
    return { burn, source: [...to, near, ...middle, l.radius / away, ...glow, wide * 1.12, ...side, tile, ...over, RAYS, ...above, FLOOR, ...dome, this.dark ? 1 : 0, ...SKY, ground, ...walls, this.beat] };
  }

  /** Где повесить фонарь, если его ещё не двигали. */
  static place(l: Light, scene: Pick<View, "look" | "distance">): Vec3 | null { return l.shy ? along(scene.look, unit(l.way), l.away * scene.distance) : null; }

  draw(encoder: GPUCommandEncoder, camera: Camera, count: number, target = this.canvas.getCurrentTexture()): void {
    if (!this.heap || this.model!.freezes !== this.firm) this.refine();
    this.gpu.queue.writeBuffer(this.field, 24, new Uint32Array([count]));
    const { source, burn } = this.source(), [solids, bars] = this.counts;
    this.gpu.queue.writeBuffer(this.field, 32, new Float32Array(source.slice(0, 8)));
    this.gpu.queue.writeBuffer(this.eye, 0, new Float32Array([
      ...camera.eye, camera.lens, ...camera.right, camera.aspect, ...camera.up, solids!, ...camera.forward, bars!, target.width, target.height, this.hazes, this.model!.windy ? 1 : 0, ...this.scene!.cells, this.scene!.size, ...this.stuff, ...BURNS, this.firmBends, ...burn, 0, ...this.looks, ...source]));
    const bind = (pipe: GPURenderPipeline | GPUComputePipeline, shelf: Record<number, GPUBindingResource>) => this.gpu.createBindGroup({
      layout: pipe.getBindGroupLayout(0), entries: [{ binding: 0, resource: { buffer: this.eye } }, ...Object.entries(shelf).map(([n, resource]) => ({ binding: Number(n), resource }))],
    });
    const [x, y, z] = this.scene!.cells, whole = [x, y, z].map(c => Math.ceil(c / 4)) as [number, number, number];
    const shine = this.beat < 8 || this.frames++ % LIGHT === 0, sheet = (n: number) => this.lit[n % 2]!.createView({ dimension: "2d-array" }), now = sheet(this.beat), past = sheet(this.beat + 1);
    const matter = { 1: { buffer: this.boxes! }, 2: this.skin!.createView(), 3: this.crust.createView(), 4: this.haze!.createView(), 5: this.soft, 6: past };
    if (shine) encoder.clearBuffer(this.rays, 0, RAYS * RAYS * 24);
    const work = encoder.beginComputePass();
    if (this.model!.windy) { work.setPipeline(this.hazePipe); work.setBindGroup(0, this.hazeBind!); work.dispatchWorkgroups(...whole); }
    this.finePipes[this.firm ? 1 : 0]!.forEach((pipe, k) => { work.setPipeline(pipe); work.setBindGroup(0, this.fineBinds[k]!); if (k < 2) work.dispatchWorkgroups(Math.ceil(count / 64)); else work.dispatchWorkgroups(...[x, y, z].map(c => Math.ceil(c * FINE / 4)) as [number, number, number]); });
    work.setPipeline(this.skinPipe); work.setBindGroup(0, this.skinBind!); work.dispatchWorkgroups(...whole);
    const { rays, first } = this, fly = (pipe: GPUComputePipeline, shelf: Record<number, GPUBindingResource>, wide = RAYS / 8) => { work.setPipeline(pipe); work.setBindGroup(0, bind(pipe, shelf)); work.dispatchWorkgroups(wide, wide); };
    const flight = { ...matter, 7: { buffer: rays }, 8: { buffer: first } };
    if (shine) {
    // Где стоят непрозрачные препятствия, пересчитываем, только если сдвинулся источник или само препятствие.
    const stands = this.dark ? "" : source.slice(0, 24).join(); if (!stands || stands !== this.stood) { this.stood = stands; fly(this.photons[0]!, flight); for (const pipe of this.nearest) fly(pipe, { 8: { buffer: first } }); }
    fly(this.photons[1]!, flight, RAYS / 16); for (const pipe of this.settle) fly(pipe, { 6: past, 7: { buffer: rays }, 8: { buffer: first }, 9: now });
    }
    work.end();
    const see = encoder.beginRenderPass({ colorAttachments: [{ view: target.createView(), loadOp: "clear", storeOp: "store", clearValue: [0, 0, 0, 1] }] });
    see.setPipeline(this.look); see.setBindGroup(0, bind(this.look, { ...matter, 6: shine ? now : past })); see.draw(3); see.end();
    if (shine) this.beat++;
  }
}
