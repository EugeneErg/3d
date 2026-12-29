import { atOnce, type Maker } from "../device/build";
import grain from "./grain.wgsl";
import light from "../laws/light.wgsl";
import eye from "./eye.wgsl";

/** Что разложено по номерам привязки. */
export type Shelf = Record<number, GPUBindingResource>;
export const PICTURE = "rgba16float" as const;

/** Общее для всех частей картинки: собрать программу, завести сетку, разложить данные. Сам ничего не рисует. */
export class Easel {
  /** Глаз, сцена и источник: их видят все, кто следит за светом. */
  readonly eye: GPUBuffer;
  /** Сетка мира: её видят те, кто работает по клеткам. */
  readonly field: GPUBuffer;

  constructor(readonly gpu: GPUDevice) {
    this.eye = this.shared(608 + 32 + 640); this.field = this.shared(64);
  }

  private shared(size: number): GPUBuffer { return this.gpu.createBuffer({ size, usage: GPUBufferUsage.UNIFORM | GPUBufferUsage.COPY_DST }); }

  plain(code: string): GPUShaderModule { return this.gpu.createShaderModule({ code }); }
  /** Программа, которой нужны глаз и законы света. */
  sighted(code: string): GPUShaderModule { return this.plain(eye + light + grain + code); }

  count(name: string, module: GPUShaderModule, constants: Record<string, number> = {}, maker: Maker = atOnce(this.gpu)): GPUComputePipeline {
    return maker(name, { label: name, layout: "auto", compute: { module, constants } });
  }

  store(size: number, more = 0): GPUBuffer { return this.gpu.createBuffer({ size, usage: GPUBufferUsage.STORAGE | more }); }

  grid(size: readonly number[], format: GPUTextureFormat = PICTURE): GPUTexture {
    return this.gpu.createTexture({ size, dimension: "3d", format, usage: GPUTextureUsage.STORAGE_BINDING | GPUTextureUsage.TEXTURE_BINDING });
  }

  /** Нулевая полка – глаз, дальше как сказано. */
  before(pipe: GPURenderPipeline | GPUComputePipeline, shelf: Shelf): GPUBindGroup { return this.bind(pipe, { 0: { buffer: this.eye }, ...shelf }); }
  /** Нулевая полка – сетка, дальше подряд. */
  over(pipe: GPUComputePipeline, ...rest: GPUBindingResource[]): GPUBindGroup { return this.bind(pipe, { ...[{ buffer: this.field }, ...rest] }); }
  /** Полки как сказано. */
  bind(pipe: GPURenderPipeline | GPUComputePipeline, shelf: Shelf): GPUBindGroup {
    return this.gpu.createBindGroup({ layout: pipe.getBindGroupLayout(0), entries: Object.entries(shelf).map(([n, resource]) => ({ binding: Number(n), resource })) });
  }
}
/** Поставить программу в очередь. */
export function run(work: GPUComputePassEncoder, pipe: GPUComputePipeline, shelf: GPUBindGroup, ...groups: number[]): void {
  work.setPipeline(pipe); work.setBindGroup(0, shelf); work.dispatchWorkgroups(groups[0]!, groups[1], groups[2]);
}
