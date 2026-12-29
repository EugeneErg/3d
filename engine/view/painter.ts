import look from "./look.wgsl";
import shade from "./shade.wgsl";
import world from "./world.wgsl";
import { build } from "../device/build";
import { BURNS } from "../laws/light";
import { RISE, SOIL } from "../matter/lights";
import type { Camera } from "../math/camera";
import { densityOf } from "../world/world";
import { Easel } from "./easel";
import { Fog } from "./fog";
import { Glare, RAYS } from "./glare";
import { shone, type Lamp } from "./lamp";
import type { Model, Sight } from "./model";
import { FINE, Surface } from "./surface";
import { Hollow } from "./hollow";
import { barsOf, grainRows, grainsOf, tonesOf, type Tones } from "./tones";

/** Половина стороны площадки, на которой стоит сцена, м. Дальше – только небо. */
const PLATFORM = 4;

/** Рисует мир: знает порядок и складывает вместе поверхность, туман и свет. Физику только читает. */
export class Painter {
  private readonly easel: Easel; private readonly surface: Surface; private readonly fog: Fog; private readonly glare: Glare; private readonly hollow: Hollow;
  private readonly looks: GPURenderPipeline[]; private readonly soft: GPUSampler;
  private bars: { buffer: GPUBuffer; solids: number; all: number } | null = null;
  private scene!: Sight; private model!: Model; private tones!: Tones; private grains: number[] = [];
  /** Состояние мира, по которому построена поверхность, и всё, от чего зависит последний показанный кадр. */
  private built = -1; private shown = "";
  lamp: Lamp | null = null;

  constructor(private readonly gpu: GPUDevice, private readonly canvas: GPUCanvasContext, format: GPUTextureFormat) {
    const easel = this.easel = new Easel(gpu), module = easel.sighted(world + shade + look);
    this.looks = [0, 1].map(firm => build(gpu, "look", () => gpu.createRenderPipeline({ layout: "auto", vertex: { module, entryPoint: "vs" }, fragment: { module, entryPoint: "fs", targets: [{ format }], constants: { firm } } })));
    this.glare = new Glare(easel); this.surface = new Surface(easel); this.fog = new Fog(easel); this.hollow = new Hollow(easel);
    this.soft = gpu.createSampler({ magFilter: "linear", minFilter: "linear" });
  }

  show(scene: Sight, model: Model): void {
    this.scene = scene; this.model = model; const grains = grainsOf(scene); this.grains = grainRows(grains); this.tones = tonesOf(scene, grains); this.glare.restart(); this.built = -1; this.shown = "";
    const { data, solids, all } = barsOf(scene.boxes, grains);
    this.bars?.buffer.destroy(); this.bars = { buffer: this.easel.store(data.byteLength, GPUBufferUsage.COPY_DST), solids, all };
    this.gpu.queue.writeBuffer(this.bars.buffer, 0, data);
    const raw = new ArrayBuffer(32);
    new Uint32Array(raw).set(scene.cells); new Float32Array(raw).set([scene.size, scene.dust, densityOf(scene)], 3); new Uint32Array(raw).set([0, FINE], 6);
    this.gpu.queue.writeBuffer(this.easel.field, 0, raw);
    this.surface.show(scene, model); this.fog.show(scene, model); this.hollow.show(scene, this.surface.coarse(), this.fog.view());
  }

  /** to – куда рисовать, если не на экран. На экран тот же самый кадр второй раз не рисуем: он там и так остался. */
  draw(encoder: GPUCommandEncoder, camera: Camera, count: number, to?: GPUTexture): void {
    const { easel, surface, fog, hollow, glare, scene, tones, model: { windy, freezes, edition, layout } } = this, look = this.looks[Number(freezes)]!;
    const { shines, burn } = shone(this.lamp!, scene, RAYS, tones.dark), { width, height } = this.canvas.canvas, source = shines.join(), view = `${edition} ${source} ${camera.eye} ${camera.forward} ${camera.aspect} ${width} ${height}`;
    if (!to && view === this.shown && glare.settled) return;
    if (!to) this.shown = view;
    const target = to ?? this.canvas.getCurrentTexture(); surface.ready();
    this.tell(camera, count, target, shines, burn);
    const matter = { 1: { buffer: this.bars!.buffer }, 2: surface.coarse(), 3: surface.exact(), 4: fog.view(), 5: this.soft, 14: hollow.view(), 10: surface.planes() }, whole = scene.cells.map(c => Math.ceil(c / 4)), shine = glare.due(`${layout} ${source}`, edition);
    if (shine) glare.clear(encoder);
    const work = encoder.beginComputePass();
    if (edition !== this.built) { this.built = edition; if (windy) fog.update(work, whole); surface.update(work, count, whole); hollow.update(work); }
    // Препятствия, которые не движутся, пересчитываем, только если сдвинулся источник.
    if (shine) glare.update(work, matter, tones.dark ? null : shines.slice(0, 24).join(), freezes);
    work.end();
    const see = encoder.beginRenderPass({ colorAttachments: [{ view: target.createView(), loadOp: "clear", storeOp: "store", clearValue: [0, 0, 0, 1] }] });
    see.setPipeline(look); see.setBindGroup(0, easel.before(look, { ...matter, 6: glare.last(), 11: surface.owners(), 12: { buffer: this.model.memory.place }, 13: { buffer: this.model.memory.shape } })); see.draw(3); see.end();
  }

  /** Всё, что программы картинки знают о глазе, сцене и источнике. Порядок – как в eye.wgsl. */
  private tell(camera: Camera, count: number, { width, height }: GPUTexture, shines: number[], burn: readonly number[]): void {
    const { gpu: { queue }, easel, scene, tones, bars } = this;
    queue.writeBuffer(easel.field, 24, new Uint32Array([count])); queue.writeBuffer(easel.field, 32, new Float32Array(shines.slice(0, 8)));
    queue.writeBuffer(easel.eye, 0, new Float32Array([
      ...camera.eye, camera.lens, ...camera.right, camera.aspect, ...camera.up, bars!.solids, ...camera.forward, bars!.all, width, height, RISE, this.model.windy ? 1 : 0, ...scene.cells, scene.size,
      ...tones.poured, ...BURNS, PLATFORM, ...SOIL, 0, ...burn, 0, ...tones.kinds, ...tones.clears, ...tones.hazes, ...tones.drawn, ...this.grains, ...shines, this.glare.beat]));
  }
}
