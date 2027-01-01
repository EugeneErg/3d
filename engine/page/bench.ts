import { LIGHTS } from "../matter/lights";
import { GLYCERIN, HONEY, OIL, SUBSTANCES, WATER, type Substance } from "../matter/substances";
import type { Vec3 } from "../math/vector";
import type { Hand } from "../world/world";
import { read } from "../device/read";
import { RECORD } from "../ways/gpu/bodies/store";
import { Shore } from "../ways/gpu/shore/shore";
import { Solver } from "../ways/gpu/solver";
import { cook, type Top } from "../world/recipe";
import type { Scene } from "../world/scene";
import { calm, dam, forge, pot, spread, wave, type Case } from "../world/trials";
import type { Menu } from "./menu";
import type { Stage } from "./stage";
import { copyOf, paste } from "./copy";
import type { Trouble } from "./trouble";

/** Для проверок: шагать, читать места частиц и снимать картинку. Самой странице не нужно. */
export function bench(stage: Stage, menu: Menu, trouble: Trouble) {
  const { gpu, canvas, format, camera, painter } = stage;
  const flows = () => { const { flows } = stage.way; if (!flows) throw new Error("здесь ничего не течёт"); return flows; };
  const run = async (n: number, part = 1): Promise<void> => { for (let i = 0; i < n; i++) { stage.pour(); const e = gpu.createCommandEncoder(); stage.way.frame(e, part); gpu.queue.submit([e.finish()]); stage.diary.time += part; if (i % 4 === 3) await gpu.queue.onSubmittedWorkDone(); } };
  return {
    calm: (n: number) => cook(calm(n)), wave: (n: number) => cook(wave(n)), spread: (s: Substance[], h?: number) => cook(spread(s, h)), STUFFS: { WATER, OIL, GLYCERIN, HONEY }, dam: (n: number, s?: Substance) => cook(dam(n, s)), forge: (s: Substance, c: Case) => cook(forge(s, c)), SUBSTANCES, camera, painter,
    pot: (s: Substance, outside: number, warmth: number, stove: number, top?: Top) => cook(pot(s, outside, warmth, stove, top)),
    hand: (h: Hand | null) => { stage.push(h); }, lead: (to: Vec3) => { stage.guide(to); },
    /** Инструмент сцены по номеру: коснуться точки, вести, убрать; воздух – сразу. */
    use: (n: number, at: Vec3) => { const t = stage.scene.tools[n]!; if (t.kind === "air") stage.air(t.warmth); else { stage.tool = t; stage.use(at); } }, drop: () => stage.lead(null), kin: () => stage.way.count,
    stop: () => { stage.busy = true; }, open: menu.open.bind(menu), 
    build: (scene: Scene, keepLook = false) => stage.build(scene, menu.light, keepLook), light: (n: number) => { menu.light = LIGHTS[n]!; },
    audit: () => flows().audit(), scene: () => stage.scene,
    pull: (g: Vec3, pulls: Scene["pulls"] = []) => { const { scene } = stage; scene.gravity = g; scene.pulls = pulls; scene.mesh = !g[1]; },
    run,
    /** Сцена текстом, как у кнопки «Копия», и обратно. */
    copy: () => copyOf(stage, menu, trouble, 0), paste: (from: string, replay = false) => paste(stage, menu, from, async parts => { await run(Math.floor(parts)); if (parts % 1 > 0) await run(1, parts % 1); }, replay),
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
      const { sight } = stage.way; if (!sight.things) return []; const f = new Float32Array(await read(gpu, sight.things.body)), u = new Uint32Array(f.buffer);
      return Array.from({ length: sight.things.slots }, (_, k) => k).filter(k => u[k * RECORD + 31]).map(k => { const o = k * RECORD; return { fixed: !f[o + 3], mass: f[o + 3] ? 1 / f[o + 3]! : 0, reach: f[o + 15], kind: f[o + 23], at: [...f.slice(o, o + 3)], speed: [...f.slice(o + 8, o + 11)], alive: true }; });
    },
    /** Память ядра как есть: проверкам нужно видеть то, чего страница не показывает. */
    async read(from: "place" | "room" | "flow" | "motion" | "mixes" | "store" | "seen" | "wind" | "lift" | "clump" | "shape" = "place") {
      const water = stage.way instanceof Shore ? stage.way.solver : stage.way; if (!(water instanceof Solver)) throw new Error("здесь нет частиц, см. things"); const { memory, count } = water, raw = await read(gpu, memory[from], from === "place" ? count * 16 : undefined); return Array.from(from === "clump" ? new Int32Array(raw) : new Float32Array(raw));
    },
  };
}
