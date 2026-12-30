// Пресс вживую: человек двигает плиту, кубы мнутся в каждом кадре.
import binary from "../../../build/press.wasm";
import type { StiffScene } from "../../../web/src/domain/scene.ts";
import type { Stuff } from "../../../web/src/domain/stiff.ts";
import { iron, lead, rubber, steel } from "../../../web/src/domain/stiff.ts";
import type { Shapes } from "../../../web/src/infrastructure/stiffEngine.ts";
import { StiffRenderer } from "../../../web/src/infrastructure/stiffRenderer.ts";
import { OrbitCamera } from "../../../web/src/ui/orbitCamera.ts";
import { walk, where } from "./stage.ts";

interface Core {
  memory: WebAssembly.Memory; __wasm_call_ctors(): void; open(grain: number, dice: number): void;
  step(k: number, dt: number, pace: number): void; plateAt(k: number): number; force(k: number): number; high(k: number): number; parts(k: number): number;
  corners(): number; drawCorners(): number;
}
const names = ["Железо", "Свинец", "Резина"], stuffs: Stuff[] = [iron, lead, rubber, steel];
const scene = { kind: "stiff", title: "", hint: "", vessel: [0.6, 0.3, 0.6], heatPace: 1, pools: [], bodies: [], planets: [] } as unknown as StiffScene;
const grain = 0.02, quickest = 0.1;  // м; м/с – быстрее плита не едет
const find = <T extends HTMLElement>(id: string): T => document.getElementById(id) as T;

async function start(): Promise<void> {
  const canvas = find<HTMLCanvasElement>("view"), gl = canvas.getContext("webgl2", { antialias: false, alpha: false, powerPreference: "high-performance" });
  if (!gl?.getExtension("EXT_color_buffer_float")) throw new Error("Нужен браузер с WebGL 2");
  const core = (await WebAssembly.instantiate(binary as unknown as BufferSource, {})).instance.exports as unknown as Core;
  core.__wasm_call_ctors();
  const renderer = new StiffRenderer(gl, canvas), camera = new OrbitCamera();
  camera.yaw = 0.35; camera.pitch = 0.3; camera.approach([0.3, 0.04, 0.3], 1.0);
  walk(canvas, camera);
  const labels = names.map((name) => { const p = document.createElement("p"); p.innerHTML = `<b>${name}</b><span></span>`; find("labels").append(p); return p; });
  const lever = find<HTMLInputElement>("lever"), spent = names.map(() => 0);
  let dice = 77123, last = 0, usual = 0, worst = 0;
  const open = (): void => { core.open(grain, dice); lever.value = "110"; worst = usual = 0; };
  open();
  find("fresh").onclick = () => { dice += 7919; open(); };
  const frame = (now: number): void => {
    const dt = Math.min(1 / 30, last ? (now - last) / 1000 : 1 / 60);
    last = now;
    let all = 0;
    if (dt > 0) names.forEach((_, k) => {
      const pace = Math.max(-quickest, Math.min(quickest, (core.plateAt(k) - Number(lever.value) / 1000) / dt)), t = performance.now();
      core.step(k, dt, pace);
      const ms = performance.now() - t;
      all += ms; spent[k] = spent[k]! * 0.9 + ms * 0.1;
    });
    usual = usual * 0.9 + all * 0.1; worst = Math.max(worst, all);
    renderer.draw(scene, { corners: new Float32Array(core.memory.buffer, core.corners(), core.drawCorners() * 11), balls: new Float32Array(), drops: new Float32Array(), dropSize: 1 } as unknown as Shapes, stuffs, camera);
    labels.forEach((p, k) => {
      p.style.transform = where(canvas, camera, [0.12 + 0.18 * k, -0.012, 0.38]);
      const tons = core.force(k) / 9810;
      p.lastElementChild!.innerHTML = `${(core.high(k) * 1000).toFixed(0)} мм<br>сила ${tons < 10 ? tons.toFixed(1) : tons.toFixed(0)} т<br>счёт ${spent[k]!.toFixed(1)} мс`;
    });
    find("time").textContent = `счёт на кадр ${usual.toFixed(1)} мс, худший ${worst.toFixed(0)} мс`;
    requestAnimationFrame(frame);
  };
  requestAnimationFrame(frame);
}

start().catch((e: unknown) => { find("time").textContent = e instanceof Error ? e.message : String(e); });
