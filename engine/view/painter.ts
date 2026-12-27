import eye from "./eye.wgsl";
import boxes from "./boxes.wgsl";
import drops from "./drops.wgsl";
import skin from "./skin.wgsl";
import glass from "./glass.wgsl";
import mist from "./mist.wgsl";
import haze from "./haze.wgsl";
import water from "./water.wgsl";
import compose from "./compose.wgsl";
import { GLASS } from "../matter/substances";
import type { Camera } from "../math/camera";
import { densityOf, type Scene } from "../world/scene";

const KIND = { wall: 0, edge: 1, floor: 2, glass: 3, metal: 4 } as const;
const EYE_BYTES = 128;
const DEPTH = "depth32float" as const;

/** Рисует мир. Только читает: места частиц берёт прямо из памяти видеокарты. */
export class Painter {
  private readonly pipes: Record<"boxes" | "water" | "drops" | "compose" | "mist" | "glass", GPURenderPipeline>;
  private readonly eye: GPUBuffer;
  private readonly soft: GPUSampler;
  private sheets: Record<string, GPUTexture> = {};
  private boxes: GPUBuffer | null = null;
  private boxCount = 0;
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
  private radius = 0.02;
  /** Как налитое гасит свет, металл ли оно, и его цвет. */
  private look: number[] = [];
  private w = 0; private h = 0;

  constructor(private readonly gpu: GPUDevice, private readonly canvas: GPUCanvasContext, format: GPUTextureFormat) {
    const module = (code: string) => gpu.createShaderModule({ code: eye + code });
    const pipe = (code: string, entry: string, targets: GPUColorTargetState[], more: Partial<GPURenderPipelineDescriptor> = {}, buffers?: GPUVertexBufferLayout[]) => {
      const m = module(code);
      return gpu.createRenderPipeline({
        layout: "auto", vertex: { module: m, entryPoint: "vs", buffers }, fragment: { module: m, entryPoint: entry, targets }, ...more,
      });
    };
    const depth: GPUDepthStencilState = { format: DEPTH, depthWriteEnabled: true, depthCompare: "less" };
    const box: GPUVertexBufferLayout = {
      arrayStride: 32, stepMode: "instance",
      attributes: [{ shaderLocation: 0, offset: 0, format: "float32x4" }, { shaderLocation: 1, offset: 16, format: "float32x4" }],
    };
    const one: GPUBlendComponent = { srcFactor: "one", dstFactor: "one", operation: "add" };
    const blend: GPUBlendState = { color: { srcFactor: "src-alpha", dstFactor: "one-minus-src-alpha", operation: "add" }, alpha: one };
    // Глубина, куда смотрит поверхность, толщина: толщина складывается.
    const wet: GPUColorTargetState[] = [{ format: "r32float" }, { format: "rgba16float" }, { format: "r16float", blend: { color: one, alpha: one } }];
    this.pipes = {
      boxes: pipe(boxes, "fs", [{ format: "rgba8unorm" }, { format: "r32float" }], { depthStencil: depth }, [box]),
      water: pipe(water, "fs", wet, { depthStencil: depth }),
      drops: pipe(drops, "fs", wet, { depthStencil: depth }),
      compose: pipe(compose, "fs", [{ format }]),
      glass: pipe(glass, "fs", [{ format, blend }], {}, [box]),
      mist: pipe(mist, "fs", [{ format, blend: { color: { srcFactor: "one", dstFactor: "one-minus-src-alpha", operation: "add" }, alpha: one } }]),
    };
    this.eye = gpu.createBuffer({ size: EYE_BYTES, usage: GPUBufferUsage.UNIFORM | GPUBufferUsage.COPY_DST });
    this.skinPipe = gpu.createComputePipeline({ layout: "auto", compute: { module: gpu.createShaderModule({ code: skin }) } });
    this.hazePipe = gpu.createComputePipeline({ layout: "auto", compute: { module: gpu.createShaderModule({ code: haze }) } });
    this.field = gpu.createBuffer({ size: 32, usage: GPUBufferUsage.UNIFORM | GPUBufferUsage.COPY_DST });
    this.soft = gpu.createSampler({ magFilter: "linear", minFilter: "linear" });
  }

  show(scene: Scene, world: { place: GPUBuffer; seen: GPUBuffer; room: GPUBuffer; store: GPUBuffer; clump: GPUBuffer }): void {
    const data = new Float32Array(scene.boxes.flatMap(b => [...b.min, KIND[b.kind], ...b.max, b.kind === "glass" ? GLASS.bends : 0]));
    this.boxes?.destroy();
    this.boxes = this.gpu.createBuffer({ size: data.byteLength, usage: GPUBufferUsage.VERTEX | GPUBufferUsage.COPY_DST });
    this.gpu.queue.writeBuffer(this.boxes, 0, data);
    this.boxCount = scene.boxes.length;
    this.place = world.place; this.scene = scene;
    const raw = new ArrayBuffer(32);
    new Uint32Array(raw).set(scene.cells); new Float32Array(raw).set([scene.size, scene.dust, densityOf(scene)], 3);
    this.gpu.queue.writeBuffer(this.field, 0, raw);
    this.skin?.destroy();
    this.skin = this.gpu.createTexture({ size: scene.cells, dimension: "3d", format: "rgba16float", usage: GPUTextureUsage.STORAGE_BINDING | GPUTextureUsage.TEXTURE_BINDING });
    this.skinBind = this.gpu.createBindGroup({
      layout: this.skinPipe.getBindGroupLayout(0),
      entries: [{ buffer: this.field }, { buffer: world.seen }, { buffer: world.room }, this.skin.createView(), { buffer: world.clump }].map((resource, binding) => ({ binding, resource })),
    });
    this.haze?.destroy();
    this.haze = this.gpu.createTexture({ size: scene.cells, dimension: "3d", format: "rgba16float", usage: GPUTextureUsage.STORAGE_BINDING | GPUTextureUsage.TEXTURE_BINDING });
    this.hazeBind = this.gpu.createBindGroup({
      layout: this.hazePipe.getBindGroupLayout(0),
      entries: [{ buffer: this.field }, { buffer: world.store }, { buffer: world.room }, this.haze.createView()].map((resource, binding) => ({ binding, resource })),
    });
    const of = (f: (m: Scene["kinds"][number]) => number) => scene.kinds.reduce((s, m, k) => s + scene.pours[k]! * f(m), 0), metal = of(m => m.dims) > 1e5;
    this.look = [...(metal ? [1e4, 1e4, 1e4] : [2.3, 0.55, 0.32]), metal ? 1 : 0, ...[0, 1, 2].map(c => of(m => m.tint[c]!)), 0];
    this.radius = scene.size * 0.31; // восемь частиц занимают клетку
  }

  size(w: number, h: number): void {
    if (w === this.w && h === this.h) return;
    this.w = w; this.h = h;
    for (const t of Object.values(this.sheets)) t.destroy();
    const make = (format: GPUTextureFormat) => this.gpu.createTexture({
      size: [w, h], format, usage: GPUTextureUsage.RENDER_ATTACHMENT | GPUTextureUsage.TEXTURE_BINDING,
    });
    this.sheets = {
      colour: make("rgba8unorm"), colourZ: make("r32float"), depth: make(DEPTH),
      front: make("r32float"), facing: make("rgba16float"), thick: make("r16float"),
    };
  }

  draw(encoder: GPUCommandEncoder, camera: Camera, count: number, target = this.canvas.getCurrentTexture()): void {
    const s = this.sheets, view = (n: string) => s[n]!.createView();
    this.gpu.queue.writeBuffer(this.eye, 0, new Float32Array([
      ...camera.eye, camera.lens, ...camera.right, camera.aspect, ...camera.up, this.radius, ...camera.forward, this.scene!.dusk, this.w, this.h, 0, 0, ...this.scene!.cells, this.scene!.size, ...this.look]));
    const bind = (pipe: GPURenderPipeline, ...rest: GPUBindingResource[]) => this.gpu.createBindGroup({
      layout: pipe.getBindGroupLayout(0),
      entries: [{ buffer: this.eye }, ...rest].map((resource, binding) => ({ binding, resource })),
    });
    const pass = (targets: string[], deep: boolean, body: (p: GPURenderPassEncoder) => void) => {
      const p = encoder.beginRenderPass({
        colorAttachments: targets.map(t => ({ view: view(t), loadOp: "clear" as const, storeOp: "store" as const, clearValue: [0, 0, 0, 0] })),
        depthStencilAttachment: deep ? { view: view("depth"), depthLoadOp: "clear", depthStoreOp: "discard", depthClearValue: 1 } : undefined,
      });
      body(p); p.end();
    };
    const { pipes } = this, [x, y, z] = this.scene!.cells;
    const work = encoder.beginComputePass();
    work.setPipeline(this.skinPipe); work.setBindGroup(0, this.skinBind!);
    work.dispatchWorkgroups(Math.ceil(x / 4), Math.ceil(y / 4), Math.ceil(z / 4));
    work.setPipeline(this.hazePipe); work.setBindGroup(0, this.hazeBind!); work.dispatchWorkgroups(Math.ceil(x / 8), Math.ceil(z / 8)); work.end();
    pass(["colour", "colourZ"], true, p => {
      p.setPipeline(pipes.boxes); p.setBindGroup(0, bind(pipes.boxes)); p.setVertexBuffer(0, this.boxes); p.draw(36, this.boxCount);
    });
    pass(["front", "facing", "thick"], true, p => {
      const skin = this.skin!.createView();
      p.setPipeline(pipes.water); p.setBindGroup(0, bind(pipes.water, view("colourZ"), skin, this.soft)); p.draw(3);
      if (count) { p.setPipeline(pipes.drops); p.setBindGroup(0, bind(pipes.drops, { buffer: this.place! }, skin, this.soft)); p.draw(6, count); }
    });
    const last = encoder.beginRenderPass({
      colorAttachments: [{ view: target.createView(), loadOp: "clear", storeOp: "store", clearValue: [0, 0, 0, 1] }],
    });
    last.setPipeline(pipes.compose);
    last.setBindGroup(0, bind(pipes.compose, view("front"), view("thick"), view("colour"), view("colourZ"), this.soft, view("facing")));
    last.draw(3);
    last.setPipeline(pipes.mist); last.setBindGroup(0, bind(pipes.mist, view("colourZ"), view("front"), this.haze!.createView(), this.soft)); last.draw(3);
    last.setPipeline(pipes.glass); last.setBindGroup(0, bind(pipes.glass, view("colourZ"), view("front"))); last.setVertexBuffer(0, this.boxes); last.draw(36, this.boxCount);
    last.end();
  }
}
