// Картинка: треугольники кусков, шар, пол и тень. Физику только читает.
import code from "./paint.wgsl"; import type { V } from "./math";
export interface Pose { at: V; turn: number[]; tint: number[] }
export class Paint {
  private readonly pipes: GPURenderPipeline[]; private readonly eye: GPUBuffer; private poses!: GPUBuffer; private mesh!: GPUBuffer; private group!: GPUBindGroup; private many = 0; private depth?: GPUTexture; private blend?: GPUTexture; private readonly context: GPUCanvasContext; private readonly layout: GPUBindGroupLayout;
  constructor(private readonly gpu: GPUDevice, private readonly canvas: HTMLCanvasElement) {
    const format = navigator.gpu.getPreferredCanvasFormat(), module = gpu.createShaderModule({ code }), both = GPUShaderStage.VERTEX | GPUShaderStage.FRAGMENT; this.context = canvas.getContext("webgpu")!; this.context.configure({ device: gpu, format, alphaMode: "opaque" });
    this.layout = gpu.createBindGroupLayout({ entries: [{ binding: 0, visibility: both, buffer: {} }, { binding: 1, visibility: both, buffer: { type: "read-only-storage" } }] }); const layout = gpu.createPipelineLayout({ bindGroupLayouts: [this.layout] }), buffers: GPUVertexBufferLayout[] = [{ arrayStride: 16, attributes: [{ shaderLocation: 0, offset: 0, format: "float32x3" }, { shaderLocation: 1, offset: 12, format: "uint32" }] }];
    this.pipes = ([["ground", "floor_", []], ["shade", "dark", buffers], ["body", "solid", buffers]] as const).map(([v, f, b]) => gpu.createRenderPipeline({ layout, vertex: { module, entryPoint: v, buffers: [...b] }, fragment: { module, entryPoint: f, targets: [{ format, ...(f === "dark" ? { blend: { color: { srcFactor: "constant", dstFactor: "one-minus-constant" }, alpha: {} } as GPUBlendState } : {}) }] }, primitive: { topology: v === "ground" ? "triangle-strip" : "triangle-list" }, depthStencil: { format: "depth24plus-stencil8", depthWriteEnabled: f !== "dark", depthCompare: "less-equal", ...(f === "dark" ? { stencilFront: { compare: "equal", passOp: "increment-clamp" }, stencilBack: { compare: "equal", passOp: "increment-clamp" } } as object : {}) }, multisample: { count: 4 } }));
    this.eye = gpu.createBuffer({ size: 96, usage: GPUBufferUsage.UNIFORM | GPUBufferUsage.COPY_DST });
  }
  /** Из чего теперь мир: по списку треугольников на каждое тело. */
  shapes(skins: V[][]): void {
    this.many = skins.reduce((s, k) => s + k.length, 0); const b = new ArrayBuffer(this.many * 16), f = new Float32Array(b), u = new Uint32Array(b); let o = 0; skins.forEach((k, i) => { for (const p of k) { f.set(p, o); u[o + 3] = i; o += 4; } });
    this.mesh?.destroy(); this.poses?.destroy(); this.mesh = this.gpu.createBuffer({ size: b.byteLength, usage: GPUBufferUsage.VERTEX | GPUBufferUsage.COPY_DST }); this.gpu.queue.writeBuffer(this.mesh, 0, b); this.poses = this.gpu.createBuffer({ size: skins.length * 48, usage: GPUBufferUsage.STORAGE | GPUBufferUsage.COPY_DST });
    this.group = this.gpu.createBindGroup({ layout: this.layout, entries: [{ binding: 0, resource: { buffer: this.eye } }, { binding: 1, resource: { buffer: this.poses } }] });
  }
  draw(poses: Pose[], view: Float32Array): void {
    const { gpu, canvas, context } = this, f = new Float32Array(poses.length * 12); poses.forEach((p, i) => { f.set(p.at, i * 12); f.set(p.turn, i * 12 + 4); f.set(p.tint, i * 12 + 8); }); gpu.queue.writeBuffer(this.poses, 0, f); const e = new Float32Array(24); e.set(view); e.set([-0.48, 0.77, -0.42, 0], 16); gpu.queue.writeBuffer(this.eye, 0, e);
    const size = [canvas.width, canvas.height] as const; if (this.depth?.width !== size[0] || this.depth.height !== size[1]) { this.depth?.destroy(); this.blend?.destroy(); const make = (format: GPUTextureFormat) => gpu.createTexture({ size, format, sampleCount: 4, usage: GPUTextureUsage.RENDER_ATTACHMENT }); this.depth = make("depth24plus-stencil8"); this.blend = make(navigator.gpu.getPreferredCanvasFormat()); }
    const c = gpu.createCommandEncoder(), p = c.beginRenderPass({ colorAttachments: [{ view: this.blend!.createView(), resolveTarget: context.getCurrentTexture().createView(), loadOp: "clear", storeOp: "discard", clearValue: [0.80, 0.83, 0.85, 1] }], depthStencilAttachment: { view: this.depth.createView(), depthLoadOp: "clear", depthStoreOp: "discard", depthClearValue: 1, stencilLoadOp: "clear", stencilStoreOp: "discard" } });
    p.setBindGroup(0, this.group); p.setBlendConstant([0.35, 0.35, 0.35, 1]); p.setPipeline(this.pipes[0]!); p.draw(4); p.setVertexBuffer(0, this.mesh); for (const k of [1, 2]) { p.setPipeline(this.pipes[k]!); p.draw(this.many); } p.end(); gpu.queue.submit([c.finish()]);
  }
}
