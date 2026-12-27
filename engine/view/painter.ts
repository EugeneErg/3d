import eye from "./eye.wgsl";
import boxes from "./boxes.wgsl";
import drops from "./drops.wgsl";
import smooth from "./smooth.wgsl";
import compose from "./compose.wgsl";
import type { Camera } from "../math/camera";
import type { Scene } from "../world/scene";

const KIND = { wall: 0, edge: 1, floor: 2 } as const;
const EYE_BYTES = 80;
const DEPTH = "depth32float" as const;

/** Рисует мир. Только читает: места частиц берёт прямо из памяти видеокарты. */
export class Painter {
  private readonly pipes: Record<"boxes" | "front" | "thick" | "smooth" | "compose", GPURenderPipeline>;
  private readonly eyes: GPUBuffer[];
  private readonly soft: GPUSampler;
  private sheets: Record<string, GPUTexture> = {};
  private boxes: GPUBuffer | null = null;
  private boxCount = 0;
  private place: GPUBuffer | null = null;
  private radius = 0.02;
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
    this.pipes = {
      boxes: pipe(boxes, "fs", [{ format: "rgba8unorm" }, { format: "r32float" }], { depthStencil: depth }, [box]),
      front: pipe(drops, "front", [{ format: "r32float" }], { depthStencil: depth }),
      thick: pipe(drops, "thick", [{ format: "r16float", blend: { color: one, alpha: one } }]),
      smooth: pipe(smooth, "fs", [{ format: "r32float" }]),
      compose: pipe(compose, "fs", [{ format }]),
    };
    // Вдоль и поперёк: сглаживание проходит дважды, каждому направлению свои числа.
    this.eyes = [0, 1].map(() => gpu.createBuffer({ size: EYE_BYTES, usage: GPUBufferUsage.UNIFORM | GPUBufferUsage.COPY_DST }));
    this.soft = gpu.createSampler({ magFilter: "linear", minFilter: "linear" });
  }

  show(scene: Scene, place: GPUBuffer): void {
    const data = new Float32Array(scene.boxes.flatMap(b => [...b.min, KIND[b.kind], ...b.max, 0]));
    this.boxes?.destroy();
    this.boxes = this.gpu.createBuffer({ size: data.byteLength, usage: GPUBufferUsage.VERTEX | GPUBufferUsage.COPY_DST });
    this.gpu.queue.writeBuffer(this.boxes, 0, data);
    this.boxCount = scene.boxes.length;
    this.place = place;
    this.radius = scene.size * 0.62;
  }

  size(w: number, h: number): void {
    if (w === this.w && h === this.h) return;
    this.w = w; this.h = h;
    for (const t of Object.values(this.sheets)) t.destroy();
    const make = (format: GPUTextureFormat, part = 1) => this.gpu.createTexture({
      size: [Math.ceil(w * part), Math.ceil(h * part)], format, usage: GPUTextureUsage.RENDER_ATTACHMENT | GPUTextureUsage.TEXTURE_BINDING,
    });
    this.sheets = {
      colour: make("rgba8unorm"), colourZ: make("r32float"), depth: make(DEPTH),
      a: make("r32float"), b: make("r32float"), thick: make("r16float", 0.5),
    };
  }

  draw(encoder: GPUCommandEncoder, camera: Camera, count: number, target = this.canvas.getCurrentTexture()): void {
    const s = this.sheets, view = (n: string) => s[n]!.createView();
    [[1, 0], [0, 1]].forEach((way, i) => this.gpu.queue.writeBuffer(this.eyes[i]!, 0, new Float32Array([
      ...camera.eye, camera.lens, ...camera.right, camera.aspect, ...camera.up, this.radius, ...camera.forward, 0, this.w, this.h, ...way])));
    const bind = (pipe: GPURenderPipeline, eyeAt: number, ...rest: GPUBindingResource[]) => this.gpu.createBindGroup({
      layout: pipe.getBindGroupLayout(0),
      entries: [{ buffer: this.eyes[eyeAt]! }, ...rest].map((resource, binding) => ({ binding, resource })),
    });
    const pass = (targets: string[], deep: boolean, body: (p: GPURenderPassEncoder) => void) => {
      const p = encoder.beginRenderPass({
        colorAttachments: targets.map(t => ({ view: view(t), loadOp: "clear" as const, storeOp: "store" as const, clearValue: [0, 0, 0, 0] })),
        depthStencilAttachment: deep ? { view: view("depth"), depthLoadOp: "clear", depthStoreOp: "discard", depthClearValue: 1 } : undefined,
      });
      body(p); p.end();
    };
    const { pipes } = this;
    pass(["colour", "colourZ"], true, p => {
      p.setPipeline(pipes.boxes); p.setBindGroup(0, bind(pipes.boxes, 0)); p.setVertexBuffer(0, this.boxes); p.draw(36, this.boxCount);
    });
    const particles = (pipe: GPURenderPipeline) => (p: GPURenderPassEncoder) => {
      if (!count) return;
      p.setPipeline(pipe); p.setBindGroup(0, bind(pipe, 0, { buffer: this.place! })); p.draw(6, count);
    };
    pass(["a"], true, particles(pipes.front));
    pass(["thick"], false, particles(pipes.thick));
    for (let k = 0; k < 4; k++) {
      const [from, to] = k % 2 ? ["b", "a"] : ["a", "b"];
      pass([to!], false, p => { p.setPipeline(pipes.smooth); p.setBindGroup(0, bind(pipes.smooth, k % 2, view(from!))); p.draw(3); });
    }
    const last = encoder.beginRenderPass({
      colorAttachments: [{ view: target.createView(), loadOp: "clear", storeOp: "store", clearValue: [0, 0, 0, 1] }],
    });
    last.setPipeline(pipes.compose);
    last.setBindGroup(0, bind(pipes.compose, 0, view("a"), view("thick"), view("colour"), view("colourZ"), this.soft));
    last.draw(3); last.end();
  }
}
