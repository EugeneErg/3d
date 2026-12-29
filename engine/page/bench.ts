import { LIGHTS } from "../matter/lights";
import { SUBSTANCES, type Substance } from "../matter/substances";
import type { Vec3 } from "../math/vector";
import type { Hand } from "../world/world";
import { RECORD } from "../ways/gpu/bodies/store";
import { cook, type Top } from "../world/recipe";
import type { Scene } from "../world/scene";
import { calm, forge, pot, wave, type Case } from "../world/trials";
import type { Menu } from "./menu";
import type { Stage } from "./stage";

/** Для проверок: шагать, читать места частиц и снимать картинку. Самой странице не нужно. */
export function bench(stage: Stage, menu: Menu) {
  const { gpu, canvas, format, camera, painter } = stage;
  return {
    calm: (n: number) => cook(calm(n)), wave: (n: number) => cook(wave(n)), forge: (s: Substance, c: Case) => cook(forge(s, c)), SUBSTANCES, camera, painter,
    pot: (s: Substance, outside: number, warmth: number, stove: number, top?: Top) => cook(pot(s, outside, warmth, stove, top)),
    hand: (h: Hand | null) => { stage.solver!.hand = h; }, lead: (to: Vec3) => { stage.solver!.hold!.to = to; },
    /** Инструмент сцены по номеру: коснуться точки, вести, убрать; воздух – сразу. */
    use: (n: number, at: Vec3) => { const t = stage.scene.tools[n]!; if (t.kind === "air") stage.solver?.air(t.warmth); else { stage.tool = t; stage.use(at); } }, drop: () => stage.lead(null), kin: () => stage.way.count,
    stop: () => { stage.busy = true; }, open: menu.open.bind(menu), 
    build: (scene: Scene, keepLook = false) => stage.build(scene, menu.light, keepLook), light: (n: number) => { menu.light = LIGHTS[n]!; },
    audit: () => stage.solver!.audit(), scene: () => stage.scene,
    pull: (g: Vec3, pulls: Scene["pulls"] = []) => { const { scene } = stage; scene.gravity = g; scene.pulls = pulls; scene.mesh = !g[1]; },
    async run(n: number, part = 1) { for (let i = 0; i < n; i++) { stage.pour(); const e = gpu.createCommandEncoder(); stage.way.frame(e, part); gpu.queue.submit([e.finish()]); if (i % 4 === 3) await gpu.queue.onSubmittedWorkDone(); } },
    async draw() {
      const { width, height } = canvas, row = Math.ceil(width * 4 / 256) * 256;
      const sheet = gpu.createTexture({ size: [width, height], format, usage: GPUTextureUsage.RENDER_ATTACHMENT | GPUTextureUsage.COPY_SRC });
      const out = gpu.createBuffer({ size: row * height, usage: GPUBufferUsage.COPY_DST | GPUBufferUsage.MAP_READ });
      const e = gpu.createCommandEncoder();
      stage.draw(e, sheet);
      e.copyTextureToBuffer({ texture: sheet }, { buffer: out, bytesPerRow: row }, [width, height]);
      gpu.queue.submit([e.finish()]); await out.mapAsync(GPUMapMode.READ);
      const raw = new Uint8Array(out.getMappedRange()), flat = document.createElement("canvas");
      flat.width = width; flat.height = height;
      const pen = flat.getContext("2d")!, image = pen.createImageData(width, height), swap = format === "bgra8unorm";
      for (let y = 0; y < height; y++) for (let x = 0; x < width; x++) {
        const i = y * row + x * 4, o = (y * width + x) * 4;
        image.data[o] = raw[i + (swap ? 2 : 0)]!; image.data[o + 1] = raw[i + 1]!; image.data[o + 2] = raw[i + (swap ? 0 : 2)]!; image.data[o + 3] = 255;
      }
      pen.putImageData(image, 0, 0); sheet.destroy(); out.destroy();
      return flat.toDataURL("image/png");
    },
    /** Твёрдые тела: места, скорости, живо ли. Первыми идут стенки. Масса и до самой дальней точки – чтобы сверять осколки с целым. */
    async things() {
      const { bodies } = stage; if (!bodies) return []; const size = bodies.slots * RECORD * 4, out = gpu.createBuffer({ size, usage: GPUBufferUsage.COPY_DST | GPUBufferUsage.MAP_READ }), e = gpu.createCommandEncoder(); e.copyBufferToBuffer(bodies.body, 0, out, 0, size); gpu.queue.submit([e.finish()]);
      await out.mapAsync(GPUMapMode.READ); const f = new Float32Array(out.getMappedRange().slice(0)), u = new Uint32Array(f.buffer); out.destroy(); return Array.from({ length: bodies.slots }, (_, k) => k).filter(k => u[k * RECORD + 31]).map(k => { const o = k * RECORD; return { fixed: !f[o + 3], mass: f[o + 3] ? 1 / f[o + 3]! : 0, reach: f[o + 15], kind: f[o + 23], at: [...f.slice(o, o + 3)], speed: [...f.slice(o + 8, o + 11)], alive: u[o + 31] === 1 }; });
    },
    async read(from: "place" | "room" | "flow" | "motion" | "mixes" | "store" | "seen" | "wind" | "lift" | "clump" | "shape" = "place") {
      const { solver } = stage; if (!solver) throw new Error("здесь нет частиц, см. things"); const source = solver.memory[from], size = from === "place" ? solver.count * 16 : source.size, out = gpu.createBuffer({ size, usage: GPUBufferUsage.COPY_DST | GPUBufferUsage.MAP_READ });
      const e = gpu.createCommandEncoder(); e.copyBufferToBuffer(source, 0, out, 0, size); gpu.queue.submit([e.finish()]);
      await out.mapAsync(GPUMapMode.READ); const a = Array.from(new (from === "clump" ? Int32Array : Float32Array)(out.getMappedRange())); out.destroy(); return a;
    },
  };
}
