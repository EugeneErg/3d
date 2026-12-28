import { LIGHTS } from "../matter/lights";
import { SUBSTANCES } from "../matter/substances";
import type { Solver } from "../ways/gpu/solver";
import { calm, forge, pot, wave, type Scene, type Vec3 } from "../world/scene";
import type { Menu } from "./menu";
import type { Stage } from "./stage";

/** Для проверок: шагать, читать места частиц и снимать картинку. Самой странице не нужно. */
export function bench(stage: Stage, menu: Menu) {
  const { gpu, canvas, format, camera, painter } = stage;
  return {
    calm, wave, pot, forge, SUBSTANCES, camera, painter,
    hand: (h: Solver["hand"]) => { stage.solver.hand = h; }, lead: (to: Vec3) => { stage.solver.hold!.to = to; },
    /** Инструмент сцены по номеру: коснуться точки, вести, убрать; воздух – сразу. */
    use: (n: number, at: Vec3) => { const t = stage.solver.scene.tools[n]!; if (t.kind === "air") stage.solver.air(t.warmth); else { stage.tool = t; stage.use(at); } }, drop: () => stage.lead(null), kin: () => stage.solver.count,
    stop: () => { stage.busy = true; }, open: menu.open.bind(menu), many: (n: number) => { menu.many = n; },
    build: (scene: Scene, keepLook = false) => stage.build(scene, menu.light, keepLook), light: (n: number) => { menu.light = LIGHTS[n]!; },
    audit: () => stage.solver.audit(), scene: () => stage.solver.scene,
    pull: (g: Vec3, pulls: Scene["pulls"] = []) => { const { scene } = stage.solver; scene.gravity = g; scene.pulls = pulls; scene.mesh = !g[1]; },
    async run(n: number, part = 1) { for (let i = 0; i < n; i++) { stage.pour(); const e = gpu.createCommandEncoder(); stage.solver.frame(e, part); gpu.queue.submit([e.finish()]); if (i % 4 === 3) await gpu.queue.onSubmittedWorkDone(); } },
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
    async read(from: "place" | "room" | "flow" | "motion" | "mixes" | "store" | "seen" | "wind" | "lift" | "clump" | "shape" = "place") {
      const source = stage.solver[from], size = from === "place" ? stage.solver.count * 16 : source.size, out = gpu.createBuffer({ size, usage: GPUBufferUsage.COPY_DST | GPUBufferUsage.MAP_READ });
      const e = gpu.createCommandEncoder(); e.copyBufferToBuffer(source, 0, out, 0, size); gpu.queue.submit([e.finish()]);
      await out.mapAsync(GPUMapMode.READ); const a = Array.from(new (from === "clump" ? Int32Array : Float32Array)(out.getMappedRange())); out.destroy(); return a;
    },
  };
}
