// Два бруска: бросить навстречу, посмотреть, что стало, бросить ещё раз. Всё считается вживую.
import binary from "../../../build/crash.wasm";
import type { StiffScene } from "../../../web/src/domain/scene.ts";
import type { Stuff } from "../../../web/src/domain/stiff.ts";
import { granite, iron, lead, rubber, sand } from "../../../web/src/domain/stiff.ts";
import type { Shapes } from "../../../web/src/infrastructure/stiffEngine.ts";
import { StiffRenderer } from "../../../web/src/infrastructure/stiffRenderer.ts";
import { OrbitCamera } from "../../../web/src/ui/orbitCamera.ts";
import { walk, where } from "./stage.ts";
import { Tally } from "../../../pages/tally.ts";

interface Core {
  memory: WebAssembly.Memory; objects(): number; particles(): number; __wasm_call_ctors(): void; open(a: number, b: number, x: number, y: number, z: number, dice: number): void;
  hurl(speed: number, how: number): void; live(seconds: number, steps: number): number; busy(): number; blows(): number; told(): number; extra(): number;
  parts(k: number): number; whole(k: number): number; crumbled(): number; balls(): number; drawBalls(): number; crushed(k: number): number; at(k: number, axis: number): number; corners(): number; drawCorners(): number;
}
const whole: Stuff[] = [iron, lead, rubber, granite], stuffs: Stuff[] = [...whole, ...whole.map((s) => ({ ...sand, color: s.color }))];  // вторая четвёрка – их песок
const pulls: Record<string, readonly [number, number, number]> = { down: [0, -1, 0], up: [0, 1, 0], side: [1, 0, 0], none: [0, 0, 0] };
const scene = { kind: "stiff", title: "", hint: "", vessel: [0.96, 0.6, 0.7], heatPace: 1, pools: [], bodies: [], planets: [] } as unknown as StiffScene;
const share = 8;  // мс кадра, которые можно отдать удару: остальное – рисунку
const handful = 1;  // кругов поиска между взглядами на часы
const find = <T extends HTMLElement>(id: string): T => document.getElementById(id) as T;
const number = (x: number, digits: number): string => x.toFixed(digits).replace(".", ",");

async function start(): Promise<void> {
  const canvas = find<HTMLCanvasElement>("view"), gl = canvas.getContext("webgl2", { antialias: false, alpha: false, powerPreference: "high-performance" });
  if (!gl?.getExtension("EXT_color_buffer_float")) throw new Error("Нужен браузер с WebGL 2");
  const core = (await WebAssembly.instantiate(binary as unknown as BufferSource, {})).instance.exports as unknown as Core;
  core.__wasm_call_ctors();
  const renderer = new StiffRenderer(gl, canvas), camera = new OrbitCamera();
  camera.yaw = 0.25; camera.pitch = 0.22; camera.approach([0.48, 0.27, 0.35], canvas.clientWidth < canvas.clientHeight ? 1.5 : 1.2);
  walk(canvas, camera);
  const labels = [0, 1].map(() => { const p = document.createElement("p"); find("labels").append(p); return p; });
  const pick = (id: string): string => find<HTMLSelectElement>(id).value;
  let dice = 77123, last = 0, worst = 0, cost = 0, frames = 0, counted = 0, thrown = 0, after = 0, slow = false;
  const hurl = (): void => { core.hurl(Number(pick("speed")), ["end", "across", "walls"].indexOf(pick("how"))); counted = core.blows(); worst = cost = frames = after = 0; thrown++; slow = pick("pace") !== "1"; };
  const open = (): void => { const [x, y, z] = pulls[pick("pull")]!; core.open(Number(pick("pair")[0]), Number(pick("pair")[1]), x, y, z, dice); thrown = 0; hurl(); };
  open();
  find("again").onclick = hurl;
  find("fresh").onclick = () => { dice += 7919; open(); };
  for (const id of ["pair", "pull"]) find(id).onchange = open;
  for (const id of ["speed", "how", "pace"]) find(id).onchange = hurl;
  const tally = new Tally(() => ({ objects: core.objects(), particles: core.particles() }));
  const frame = (now: number): void => {
    const dt = Math.min(1 / 30, last ? (now - last) / 1000 : 1 / 60), pace = slow ? Number(pick("pace")) : 1;
    last = now;
    // Счёт тратит на кадр не больше share мс и ещё один такт: считаем понемногу и смотрим на часы. Не уложился – время вокруг идёт медленнее, но картинка не стоит.
    const was = core.busy() + core.blows(), t = performance.now();
    let left = dt / pace, ms = 0;
    do { left -= core.live(left, handful); ms = performance.now() - t; } while (left > 1e-9 && ms < share);
    const hit = core.busy() + core.blows() !== was || core.busy() > 0;
    if (hit) { cost += ms; frames++; }
    worst = Math.max(worst, ms);
    if ((core.blows() > counted || core.parts(0) !== 1 || core.parts(1) !== 1) && !core.busy() && (after += dt) > 1.2) slow = false;  // разлетелись – дальше как в жизни
    renderer.draw(scene, { corners: new Float32Array(core.memory.buffer, core.corners(), core.drawCorners() * 11), balls: new Float32Array(core.memory.buffer, core.balls(), core.drawBalls() * 10), drops: new Float32Array(), dropSize: 1 } as unknown as Shapes, stuffs, camera);
    labels.forEach((p, k) => {
      p.style.transform = where(canvas, camera, [core.at(k, 0), core.at(k, 1) + 0.1 + 0.05 * k, core.at(k, 2)]);
      const parts = core.parts(k);
      p.hidden = !parts;
      if (core.busy()) return;  // пока идёт удар, в смятие попал бы и сам полёт
      p.textContent = core.whole(k) && core.crushed(k) < 5e-5 ? "цел" : !core.whole(k) ? `${parts} ${parts % 10 === 1 && parts % 100 !== 11 ? "кусок" : parts % 10 > 1 && parts % 10 < 5 && (parts % 100 < 10 || parts % 100 > 20) ? "куска" : "кусков"}` : `смят на ${number(core.crushed(k) * 1000, 1)} мм`;
    });
    const sandy = core.crumbled() ? `. В песок ушло обломков: ${core.crumbled()}` : "";
    find("time").textContent = (core.blows() > counted
      ? `Бросок ${thrown}: последний удар ${number(core.told() * 1000, 2)} мс, счёт ${cost.toFixed(0)} мс на ${frames} кадр., худший кадр ${worst.toFixed(0)} мс` + (core.busy() ? "" : `, лишней энергии ${number(core.extra() * 100, 1)} %`)
      : `Бросок ${thrown}, худший кадр ${worst.toFixed(0)} мс`) + sandy;
    tally.frame(now);
    requestAnimationFrame(frame);
  };
  requestAnimationFrame(frame);
}

start().catch((e: unknown) => { find("time").textContent = e instanceof Error ? e.message : String(e); });
