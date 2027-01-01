import look from "./look.wgsl";
import shade from "./shade.wgsl";
import path from "./path.wgsl";
import { build } from "../device/build";
import { Both } from "./both";
import { BURNS } from "../laws/light";
import { PLATFORM } from "../world/vessel";
import { RISE, SOIL } from "../matter/lights";
import type { Camera } from "../math/camera";
import { Easel } from "./easel";
import { Glare, RAYS } from "./glare";
import { shone, type Lamp } from "./lamp";
import { Grid } from "./grid";
import type { Matter } from "./matter";
import type { Grains, Model, Things } from "../ways/sight";
import type { Sight } from "./model";
import { Solids } from "./solids";
import { barsOf, grainRows, grainsOf, tonesOf, type Tones } from "./tones";

/** Рисует мир: знает порядок и складывает вместе вещество и свет. Физику только читает. */
export class Painter {
  private readonly easel: Easel; private readonly glare: Glare; private readonly grid: Grid; private readonly solids: Solids; private readonly both: Both;
  /** Программы взгляда: для каждого вида мира свои, собираются, когда он впервые понадобился. */
  private readonly looks = new Map<Matter, GPURenderPipeline[]>(); private matter!: Matter;
  private bars: { buffer: GPUBuffer; solids: number; all: number } | null = null;
  private scene!: Sight; private model!: Model; private tones!: Tones; private grains: number[] = [];
  /** Состояние мира, по которому построена поверхность, и всё, от чего зависит последний показанный кадр. */
  private built = -1; private shown = "";
  lamp: Lamp | null = null;

  constructor(private readonly gpu: GPUDevice, private readonly canvas: GPUCanvasContext, private readonly format: GPUTextureFormat) {
    const easel = this.easel = new Easel(gpu); this.glare = new Glare(easel); this.grid = new Grid(easel); this.solids = new Solids(easel); this.both = new Both(this.grid, this.solids);
  }

  /** Мир из частиц, из тел или из тех и других. */
  show(scene: Sight, { grains: water, things }: { grains?: Grains; things?: Things }): void {
    if (water && things) {
      const model = { grains: water, things, get count() { return water.count + things.count; }, get edition() { return water.edition + things.edition; }, get layout() { return water.layout + things.layout; } };
      this.matter = this.both; this.model = model; this.both.show(scene, model);
    } else if (water) { this.matter = this.grid; this.model = water; this.grid.show(scene, water); } else if (things) { this.matter = this.solids; this.model = things; this.solids.show(scene, things); }
    this.scene = scene; const grains = grainsOf(scene); this.grains = grainRows(grains); this.tones = tonesOf(scene, grains); this.glare.restart(); this.built = -1; this.shown = "";
    const { data, solids, all } = barsOf(scene.boxes, grains);
    this.bars?.buffer.destroy(); this.bars = { buffer: this.easel.store(data.byteLength, GPUBufferUsage.COPY_DST), solids, all };
    this.gpu.queue.writeBuffer(this.bars.buffer, 0, data);
  }

  private look(): GPURenderPipeline {
    const { gpu, matter } = this; let all = this.looks.get(matter); if (!all) { all = this.seen(matter).map(what => build(gpu, "look", () => gpu.createRenderPipeline(what))); this.looks.set(matter, all); } return all[matter.variant]!;
  }
  private seen(matter: Matter): GPURenderPipelineDescriptor[] {
    const module = this.easel.sighted(path + matter.code + shade + look); return matter.variants.map(constants => ({ layout: "auto", vertex: { module, entryPoint: "vs" }, fragment: { module, entryPoint: "fs", targets: [{ format: this.format }], constants } }));
  }
  /** Собирает впрок программы для тех миров, каких на экране ещё не было. */
  async prepare(): Promise<void> {
    for (const matter of [this.grid, this.solids, this.both]) if (!this.looks.has(matter)) { const all = await Promise.all(this.seen(matter).map(what => this.gpu.createRenderPipelineAsync(what))); if (!this.looks.has(matter)) this.looks.set(matter, all); await this.glare.prepare(matter); }
  }

  /** to – куда рисовать, если не на экран. На экран тот же самый кадр второй раз не рисуем: он там и так остался. */
  draw(encoder: GPUCommandEncoder, camera: Camera, to?: GPUTexture): void {
    const { easel, glare, matter, scene, tones, model: { edition, layout } } = this;
    const { shines, burn } = shone(this.lamp!, scene, RAYS, tones.dark), { width, height } = this.canvas.canvas, source = shines.join(), view = `${edition} ${source} ${camera.eye} ${camera.forward} ${camera.aspect} ${width} ${height}`;
    if (!to && view === this.shown && glare.settled) return;
    if (!to) this.shown = view;
    const target = to ?? this.canvas.getCurrentTexture(); matter.ready();
    this.tell(camera, target, shines, burn);
    const bars = { 1: { buffer: this.bars!.buffer } }, look = this.look(), turn = glare.due(`${layout} ${source}`, edition);
    if (turn.flies) glare.clear(encoder);
    const work = encoder.beginComputePass();
    if (edition !== this.built) { this.built = edition; matter.update(work); }
    // Препятствия, которые не движутся, пересчитываем, только если сдвинулся источник.
    if (turn.flies || turn.lands) glare.update(work, matter, bars, tones.dark ? null : shines.slice(0, 24).join(), turn);
    work.end();
    const see = encoder.beginRenderPass({ colorAttachments: [{ view: target.createView(), loadOp: "clear", storeOp: "store", clearValue: [0, 0, 0, 1] }] });
    see.setPipeline(look); see.setBindGroup(0, easel.before(look, { ...bars, ...matter.shelf(), ...matter.own(), 6: glare.last() })); see.draw(3); see.end();
  }

  /** Всё, что программы картинки знают о глазе, сцене и источнике. Порядок – как в eye.wgsl. */
  private tell(camera: Camera, { width, height }: GPUTexture, shines: number[], burn: readonly number[]): void {
    const { gpu: { queue }, easel, scene, tones, bars, matter } = this;
    queue.writeBuffer(easel.field, 32, new Float32Array(shines.slice(0, 8)));
    queue.writeBuffer(easel.eye, 0, new Float32Array([
      ...camera.eye, camera.lens, ...camera.right, camera.aspect, ...camera.up, bars!.solids, ...camera.forward, bars!.all, width, height, RISE, matter.foggy ? 1 : 0, ...scene.cells, scene.size,
      ...tones.poured, ...BURNS, PLATFORM, ...SOIL, 0, ...burn, matter.brews ? 1 : 0, ...tones.kinds, ...tones.clears, ...tones.hazes, ...tones.drawn, ...this.grains, ...shines, this.glare.beat]));
  }
}
