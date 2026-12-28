import eye from "./eye.wgsl";
import world from "./world.wgsl";
import shade from "./shade.wgsl";
import look from "./look.wgsl";
import photons from "./photons.wgsl";
import nearest from "./nearest.wgsl";
import settle from "./settle.wgsl";
import develop from "./develop.wgsl";
import drops from "./drops.wgsl";
import skin from "./skin.wgsl";
import haze from "./haze.wgsl";
import fine from "./fine.wgsl";
import splat from "./splat.wgsl";
import crust from "./crust.wgsl";
import light from "../laws/light.wgsl";
import { arrives, FLOOR, SKY } from "../laws/light";
import { ALUMINIUM, GLASS } from "../matter/substances";
import type { Light } from "../matter/lights";
import { along, cross, dot, sub, unit, type Camera } from "../math/camera";
import { densityOf, type Box, type Scene, type Vec3 } from "../world/scene";

/** Из чего бруски: цвет, доля зеркального блеска. */
const LOOKS: Record<Exclude<Box["kind"], "floor" | "glass">, [number, number, number, number]> = { wall: [0.80, 0.42, 0.20, 0], edge: [0.24, 0.44, 0.40, 0.1], metal: [...ALUMINIUM.tint, 0.35] };
/** Поверхность твёрдого вдвое мельче клеток физики: шаг частиц и есть полклетки. */
const FINE = 2, SLOTS = 10, EYE_BYTES = 288, FIELD_BYTES = 96;
/** Лучей света на сторону карты. */
const RAYS = 512;
/** Какая доля прошлого света остаётся на новом кадре: память глаза 50 мс. */
const KEEPS = Math.exp(-1 / 60 / 0.05);
const DEPTH = "depth32float" as const, PICTURE = "rgba16float" as const, FIRST = "r32float" as const;

/** Что художник берёт у физики. Только читает. */
export interface World { place: GPUBuffer; mixes: GPUBuffer; seen: GPUBuffer; flow: GPUBuffer; room: GPUBuffer; store: GPUBuffer; clump: GPUBuffer; freezes: boolean }

/** Рисует мир. Только читает: места частиц берёт прямо из памяти видеокарты. */
export class Painter {
  private readonly pipes: Record<"look" | "develop" | "drops", GPURenderPipeline>;
  private readonly eye: GPUBuffer;
  private readonly soft: GPUSampler;
  private sheets: Record<string, GPUTexture> = {};
  private boxes: GPUBuffer | null = null;
  /** Сколько непрозрачных брусков и сколько всего. */
  private counts = [0, 0];
  /** Карта света и всё, чем она делается. */
  private readonly photons: GPUComputePipeline[]; private readonly nearest: GPUComputePipeline[]; private readonly settle: GPUComputePipeline;
  private readonly rays: GPUBuffer; private readonly first: GPUBuffer; private readonly lit: GPUTexture[];
  /** Сколько кадров подряд копится свет. С новой сценой – заново. */
  private beat = 0;
  /** Чем светим и где он стоит, если это не небо. */
  lamp: { light: Light; at: Vec3 | null } | null = null;
  private scene: Scene | null = null;
  private place: GPUBuffer | null = null;
  private skin: GPUTexture | null = null;
  private readonly skinPipe: GPUComputePipeline;
  private readonly field: GPUBuffer;
  private skinBind: GPUBindGroup | null = null;
  /** Туман по клеткам: сколько гасит метр и сколько света доходит. */
  private readonly hazePipe: GPUComputePipeline;
  private hazeBind: GPUBindGroup | null = null;
  private haze: GPUTexture | null = null;
  /** Поверхность по частицам. Заводится, когда в сцене есть чему застывать. */
  private readonly splatPipe: GPUComputePipeline; private readonly crustPipe: GPUComputePipeline;
  private crust: GPUTexture; private heap: GPUBuffer | null = null; private fineBinds: GPUBindGroup[] = [];
  private world: World | null = null;
  private radius = 0.02;
  /** Как налитое гасит свет, металл ли оно, его цвет и преломление. */
  private stuff: number[] = []; private dark = false;
  private w = 0; private h = 0;

  constructor(private readonly gpu: GPUDevice, private readonly canvas: GPUCanvasContext, format: GPUTextureFormat) {
    const module = (code: string) => gpu.createShaderModule({ code: eye + light + code });
    const pipe = (code: string, targets: GPUColorTargetState[], depthStencil?: GPUDepthStencilState) => {
      const m = module(code);
      return gpu.createRenderPipeline({ layout: "auto", vertex: { module: m, entryPoint: "vs" }, fragment: { module: m, entryPoint: "fs", targets }, depthStencil });
    };
    this.pipes = {
      look: pipe(world + shade + look, [{ format: PICTURE }, { format: FIRST }]),
      develop: pipe(develop, [{ format }], { format: DEPTH, depthWriteEnabled: false, depthCompare: "always" }),
      drops: pipe(drops, [{ format }], { format: DEPTH, depthWriteEnabled: true, depthCompare: "less" }),
    };
    const flight = module(world + shade + photons);
    this.photons = [0, 1].map(task => gpu.createComputePipeline({ layout: "auto", compute: { module: flight, constants: { task } } }));
    this.nearest = [0, 1].map(down => gpu.createComputePipeline({ layout: "auto", compute: { module: module(nearest), constants: { down } } }));
    this.settle = gpu.createComputePipeline({ layout: "auto", compute: { module: module(settle), constants: { keeps: KEEPS } } });
    this.rays = gpu.createBuffer({ size: RAYS * RAYS * 24, usage: GPUBufferUsage.STORAGE | GPUBufferUsage.COPY_DST });
    this.first = gpu.createBuffer({ size: RAYS * RAYS * 20, usage: GPUBufferUsage.STORAGE });
    this.lit = [0, 1].map(() => gpu.createTexture({ size: [RAYS, RAYS, 2], format: PICTURE, usage: GPUTextureUsage.STORAGE_BINDING | GPUTextureUsage.TEXTURE_BINDING }));
    this.eye = gpu.createBuffer({ size: EYE_BYTES, usage: GPUBufferUsage.UNIFORM | GPUBufferUsage.COPY_DST });
    this.skinPipe = gpu.createComputePipeline({ layout: "auto", compute: { module: gpu.createShaderModule({ code: skin }) } });
    this.hazePipe = gpu.createComputePipeline({ layout: "auto", compute: { module: gpu.createShaderModule({ code: haze }) } });
    const work = (code: string) => gpu.createComputePipeline({ layout: "auto", compute: { module: gpu.createShaderModule({ code: fine + code }) } });
    this.splatPipe = work(splat); this.crustPipe = work(crust); this.crust = this.grid([1, 1, 1]);
    this.field = gpu.createBuffer({ size: FIELD_BYTES, usage: GPUBufferUsage.UNIFORM | GPUBufferUsage.COPY_DST });
    this.soft = gpu.createSampler({ magFilter: "linear", minFilter: "linear" });
  }

  private grid(size: number[]): GPUTexture {
    return this.gpu.createTexture({ size, dimension: "3d", format: "rgba16float", usage: GPUTextureUsage.STORAGE_BINDING | GPUTextureUsage.TEXTURE_BINDING });
  }

  /** Заводит поверхность по частицам. */
  private refine(): void {
    const { gpu, field, world } = this, size = this.scene!.cells.map(c => c * FINE);
    this.crust.destroy(); this.crust = this.grid(size);
    this.heap = gpu.createBuffer({ size: size[0]! * size[1]! * size[2]! * SLOTS * 4, usage: GPUBufferUsage.STORAGE });
    const bind = (pipe: GPUComputePipeline, ...rest: GPUBindingResource[]) => gpu.createBindGroup({ layout: pipe.getBindGroupLayout(0), entries: [{ buffer: field }, { buffer: this.heap! }, ...rest].map((resource, binding) => ({ binding, resource })) });
    this.fineBinds = [bind(this.splatPipe, { buffer: world!.place }, { buffer: world!.mixes }, { buffer: world!.seen }, { buffer: world!.room }), bind(this.crustPipe, this.crust.createView())];
  }

  show(scene: Scene, world: World): void {
    this.beat = 0; this.world = world; this.heap?.destroy(); this.heap = null;
    const solid = scene.boxes.filter(b => b.kind !== "glass" && b.kind !== "floor"), panes = scene.boxes.filter(b => b.kind === "glass");
    const looks = (b: Box) => b.kind === "glass" || b.kind === "floor" ? [1, 1, 1, 0] : LOOKS[b.kind];
    const data = new Float32Array([...solid, ...panes].flatMap(b => [...b.min, GLASS.bends, ...b.max, looks(b)[3]!, ...looks(b), ...GLASS.absorbs, 0]));
    this.boxes?.destroy();
    this.boxes = this.gpu.createBuffer({ size: data.byteLength, usage: GPUBufferUsage.STORAGE | GPUBufferUsage.COPY_DST });
    this.gpu.queue.writeBuffer(this.boxes, 0, data);
    this.counts = [solid.length, solid.length + panes.length];
    this.place = world.place; this.scene = scene;
    const raw = new ArrayBuffer(64);
    new Uint32Array(raw).set(scene.cells); new Float32Array(raw).set([scene.size, scene.dust, densityOf(scene)], 3); new Uint32Array(raw).set([0, FINE], 6); new Float32Array(raw).set(scene.pours.map(p => p > 0 ? 1 : 0), 8);
    this.gpu.queue.writeBuffer(this.field, 0, raw);
    this.skin?.destroy();
    this.skin = this.grid(scene.cells);
    this.skinBind = this.gpu.createBindGroup({
      layout: this.skinPipe.getBindGroupLayout(0),
      entries: [{ buffer: this.field }, { buffer: world.seen }, { buffer: world.room }, this.skin.createView(), { buffer: world.clump }, { buffer: world.flow }].map((resource, binding) => ({ binding, resource })),
    });
    this.haze?.destroy();
    this.haze = this.grid(scene.cells);
    this.hazeBind = this.gpu.createBindGroup({
      layout: this.hazePipe.getBindGroupLayout(0),
      entries: [{ buffer: this.field }, { buffer: world.store }, { buffer: world.room }, this.haze.createView()].map((resource, binding) => ({ binding, resource })),
    });
    const of = (f: (m: Scene["kinds"][number]) => number) => scene.kinds.reduce((s, m, k) => s + scene.pours[k]! * f(m), 0), rgb = (f: (m: Scene["kinds"][number]) => number[]) => [0, 1, 2].map(c => of(m => f(m)[c]!));
    // Преломление твёрдого следует из плотности: молекулы те же, стоят реже или теснее (Гладстон и Дейл, 1863).
    const metal = of(m => m.absorbs[0]) > 1e5, bends = of(m => m.bends), packed = 1 + (bends - 1) * of(m => m.packs / m.density), made = scene.puts[0] && scene.kinds[scene.puts[0].made!]!;
    this.stuff = [...rgb(m => m.absorbs), metal ? 1 : 0, ...rgb(m => m.tint), bends, ...(made ? made.tint : [1, 1, 1]), packed]; this.dark = metal || !!made;
    this.radius = scene.size * 0.31; // восемь частиц занимают клетку
  }

  size(w: number, h: number): void {
    if (w === this.w && h === this.h) return;
    this.w = w; this.h = h;
    for (const t of Object.values(this.sheets)) t.destroy();
    const make = (format: GPUTextureFormat) => this.gpu.createTexture({
      size: [w, h], format, usage: GPUTextureUsage.RENDER_ATTACHMENT | GPUTextureUsage.TEXTURE_BINDING,
    });
    this.sheets = { picture: make(PICTURE), first: make(FIRST), depth: make(DEPTH) };
  }

  /** Источник глазами сцены: куда до него, как он велик, какой кусок мира накрывает карта света. */
  private source(): number[] {
    const { light: l, at } = this.lamp!, scene = this.scene!, block = scene.cells.map(c => c * scene.size) as Vec3, middle = block.map(v => v / 2) as Vec3;
    const from = at ? sub(at, middle) : l.way, away = at ? Math.hypot(...from) : l.away, to = unit(from), near = 1 / away;
    const side = unit(cross(to, Math.abs(to[1]) > 0.9 ? [1, 0, 0] : [0, 1, 0])), over = cross(side, to), { glow, above, dome, walls } = arrives(l, away, Math.max(to[1], 0.05));
    let wide = 0;
    for (let k = 0; k < 8; k++) {
      const q = block.map((v, a) => (k >> a) & 1 ? v / 2 : -v / 2) as Vec3, r = Math.max(1 - dot(q, to) * near, 0.2);
      wide = Math.max(wide, Math.abs(dot(q, side)) / r, Math.abs(dot(q, over)) / r);
    }
    const tile = scene.distance > 1.5 ? 0.25 : 0.05, ground = scene.boxes.find(b => b.kind === "floor")!.max[1];
    return [...to, near, ...middle, l.radius / away, ...glow, wide * 1.12, ...side, tile, ...over, RAYS, ...above, FLOOR, ...dome, this.dark ? 1 : 0, ...SKY, ground, ...walls, this.beat];
  }

  /** Где повесить фонарь, если его ещё не двигали. */
  static place(l: Light, scene: Scene): Vec3 | null { return l.shy ? along(scene.look, unit(l.way), l.away * scene.distance) : null; }

  draw(encoder: GPUCommandEncoder, camera: Camera, count: number, target = this.canvas.getCurrentTexture()): void {
    if (this.world!.freezes && !this.heap) this.refine();
    this.gpu.queue.writeBuffer(this.field, 24, new Uint32Array([count]));
    const s = this.sheets, view = (n: string) => s[n]!.createView(), source = this.source(), [solids, bars] = this.counts;
    this.gpu.queue.writeBuffer(this.field, 64, new Float32Array(source.slice(0, 8)));
    this.gpu.queue.writeBuffer(this.eye, 0, new Float32Array([
      ...camera.eye, camera.lens, ...camera.right, camera.aspect, ...camera.up, this.radius, ...camera.forward, this.heap ? FINE : 0, this.w, this.h, solids!, bars!, ...this.scene!.cells, this.scene!.size, ...this.stuff, ...source]));
    const bind = (pipe: GPURenderPipeline | GPUComputePipeline, shelf: Record<number, GPUBindingResource>) => this.gpu.createBindGroup({
      layout: pipe.getBindGroupLayout(0), entries: [{ binding: 0, resource: { buffer: this.eye } }, ...Object.entries(shelf).map(([n, resource]) => ({ binding: Number(n), resource }))],
    });
    const { pipes } = this, [x, y, z] = this.scene!.cells, whole = [x, y, z].map(c => Math.ceil(c / 4)) as [number, number, number];
    const now = this.lit[this.beat % 2]!.createView({ dimension: "2d-array" }), past = this.lit[1 - this.beat % 2]!.createView({ dimension: "2d-array" });
    const matter = { 1: { buffer: this.boxes! }, 2: this.skin!.createView(), 3: this.crust.createView(), 4: this.haze!.createView(), 5: this.soft, 6: past };
    encoder.clearBuffer(this.rays);
    const work = encoder.beginComputePass();
    work.setPipeline(this.skinPipe); work.setBindGroup(0, this.skinBind!); work.dispatchWorkgroups(...whole);
    work.setPipeline(this.hazePipe); work.setBindGroup(0, this.hazeBind!); work.dispatchWorkgroups(...whole);
    if (this.heap) {
      work.setPipeline(this.splatPipe); work.setBindGroup(0, this.fineBinds[0]!); work.dispatchWorkgroups(Math.ceil(count / 64));
      work.setPipeline(this.crustPipe); work.setBindGroup(0, this.fineBinds[1]!); work.dispatchWorkgroups(...[x, y, z].map(c => Math.ceil(c * FINE / 4)) as [number, number, number]);
    }
    const { rays, first } = this, fly = (pipe: GPUComputePipeline, shelf: Record<number, GPUBindingResource>) => { work.setPipeline(pipe); work.setBindGroup(0, bind(pipe, shelf)); work.dispatchWorkgroups(RAYS / 8, RAYS / 8); };
    const flight = { ...matter, 7: { buffer: rays }, 8: { buffer: first } };
    fly(this.photons[0]!, flight); for (const pipe of this.nearest) fly(pipe, { 8: { buffer: first } }); fly(this.photons[1]!, flight);
    fly(this.settle, { 6: past, 7: { buffer: rays }, 8: { buffer: first }, 9: now });
    work.end();
    const clean = { loadOp: "clear" as const, storeOp: "store" as const, clearValue: [0, 0, 0, 0] };
    const see = encoder.beginRenderPass({ colorAttachments: [{ view: view("picture"), ...clean }, { view: view("first"), ...clean }] });
    see.setPipeline(pipes.look); see.setBindGroup(0, bind(pipes.look, { ...matter, 6: now })); see.draw(3); see.end();
    const last = encoder.beginRenderPass({ colorAttachments: [{ view: target.createView(), ...clean }], depthStencilAttachment: { view: view("depth"), depthLoadOp: "clear", depthStoreOp: "discard", depthClearValue: 1 } });
    last.setPipeline(pipes.develop); last.setBindGroup(0, this.gpu.createBindGroup({ layout: pipes.develop.getBindGroupLayout(0), entries: [{ binding: 1, resource: view("picture") }] })); last.draw(3);
    if (count && !this.heap) { last.setPipeline(pipes.drops); last.setBindGroup(0, bind(pipes.drops, { 1: { buffer: this.place! }, 2: this.skin!.createView(), 3: this.soft, 4: view("picture"), 5: view("first") })); last.draw(6, count); }
    last.end(); this.beat++;
  }
}
