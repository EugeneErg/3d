// Коснуться столба – в него полетит стальной шар. Сцена «Удар» прежней страницы, закон – нынешний.
import binary from "../../../build/pillars.wasm";
import type { StiffScene } from "../../../web/src/domain/scene.ts";
import type { Stuff } from "../../../web/src/domain/stiff.ts";
import { glass, granite, ice, lead, rubber, sand, steel } from "../../../web/src/domain/stiff.ts";
import type { Shapes } from "../../../web/src/infrastructure/stiffEngine.ts";
import { StiffRenderer } from "../../../web/src/infrastructure/stiffRenderer.ts";
import { OrbitCamera } from "../../../web/src/ui/orbitCamera.ts";
import { tapped, walk, where } from "./stage.ts";
import { Tally } from "../../../pages/tally.ts";

interface Core {
  memory: WebAssembly.Memory; objects(): number; particles(): number; __wasm_call_ctors(): void; open(dice: number): void;
  hurl(x: number, y: number, z: number, dx: number, dy: number, dz: number, speed: number): number; live(seconds: number, steps: number): number; busy(): number; blows(): number;
  parts(k: number): number; whole(k: number): number; crumbled(): number; crushed(k: number): number; corners(): number; drawCorners(): number; balls(): number; drawBalls(): number;
}
const kinds: Stuff[] = [granite, ice, glass, steel, lead, rubber], names = ["Гранит", "Лёд", "Стекло", "Сталь", "Свинец", "Резина"];
const stuffs: Stuff[] = [...kinds, ...kinds.map((s) => ({ ...sand, color: s.color })), steel];  // вторая шестёрка – их песок, последним – шар
const vessel = [2.38, 1.4, 1] as const, scene = { kind: "stiff", title: "", hint: "", vessel, heatPace: 1, pools: [], bodies: [], planets: [] } as unknown as StiffScene;
const share = 10;  // мс кадра, которые можно отдать удару: остальное – рисунку
const handful = 1;  // кругов поиска между взглядами на часы
const find = <T extends HTMLElement>(id: string): T => document.getElementById(id) as T;
const many = (n: number): string => `${n} ${n % 10 === 1 && n % 100 !== 11 ? "кусок" : n % 10 > 1 && n % 10 < 5 && (n % 100 < 10 || n % 100 > 20) ? "куска" : "кусков"}`;

async function start(): Promise<void> {
  const canvas = find<HTMLCanvasElement>("view"), gl = canvas.getContext("webgl2", { antialias: false, alpha: false, powerPreference: "high-performance" });
  if (!gl?.getExtension("EXT_color_buffer_float")) throw new Error("Нужен браузер с WebGL 2");
  const core = (await WebAssembly.instantiate(binary as unknown as BufferSource, {})).instance.exports as unknown as Core;
  core.__wasm_call_ctors();
  const renderer = new StiffRenderer(gl, canvas), camera = new OrbitCamera();
  camera.frame(vessel); camera.pitch = 0.3; camera.yaw = 0.12; camera.zoom(0.8);
  walk(canvas, camera);
  const labels = names.map(() => { const p = document.createElement("p"); find("labels").append(p); return p; });
  const pick = (id: string): string => find<HTMLSelectElement>(id).value;
  let dice = 77123, last = 0, worst = 0, cost = 0, thrown = 0, quiet = 9, word = "";
  const open = (): void => { core.open(dice); worst = cost = thrown = 0; word = "Коснитесь столба: полетит стальной шар, 33 кг"; };
  open();
  find("again").onclick = () => { dice += 7919; open(); };
  tapped(canvas, camera, (from, way) => {
    const hit = core.hurl(from[0]!, from[1]!, from[2]!, way[0]!, way[1]!, way[2]!, Number(pick("speed")));
    if (hit > 0) thrown++, worst = cost = 0, word = ""; else if (hit < 0) word = "Шаров слишком много: начните заново";
  });
  const tally = new Tally(() => ({ objects: core.objects(), particles: core.particles() }));
  const frame = (now: number): void => {
    const dt = Math.min(1 / 30, last ? (now - last) / 1000 : 1 / 60);
    last = now;
    quiet = core.busy() ? 0 : quiet + dt;
    const pace = quiet < 0.3 ? Number(pick("pace")) : 1;  // замедляем только сам удар
    const was = core.busy() + core.blows(), t = performance.now();
    let left = dt / pace, ms = 0;
    do { left -= core.live(left, handful); ms = performance.now() - t; } while (left > 1e-9 && ms < share);
    if (core.busy() + core.blows() !== was || core.busy() > 0) cost += ms;
    worst = Math.max(worst, ms);
    renderer.draw(scene, { corners: new Float32Array(core.memory.buffer, core.corners(), core.drawCorners() * 11), balls: new Float32Array(core.memory.buffer, core.balls(), core.drawBalls() * 10), drops: new Float32Array(), dropSize: 1 } as unknown as Shapes, stuffs, camera);
    labels.forEach((p, k) => {
      p.style.transform = where(canvas, camera, [0.24 + 0.38 * k, k % 2 ? 1.02 : 0.8, 0.5]);
      if (core.busy()) return;
      const parts = core.parts(k), dent = core.crushed(k) * 1000, state = !parts ? "песок" : !core.whole(k) ? (parts === 1 ? "отколот край" : many(parts)) : dent < 0.1 ? "цел" : `смят на ${dent.toFixed(1).replace(".", ",")} мм`;
      p.innerHTML = `<b>${names[k]}</b>${state}`;
    });
    find("time").textContent = word || `Бросков: ${thrown}. Счёт ударов ${cost.toFixed(0)} мс, худший кадр ${worst.toFixed(0)} мс${core.crumbled() ? `, рассыпалось в крошку: ${core.crumbled()}` : ""}`;
    tally.frame(now);
    requestAnimationFrame(frame);
  };
  requestAnimationFrame(frame);
}

start().catch((e: unknown) => { find("time").textContent = e instanceof Error ? e.message : String(e); });
