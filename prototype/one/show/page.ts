// Страница записи: выбрать вещество, пустить, замедлить, покрутить. Сама ничего не считает.
import { Film } from "./film"; import { Paint } from "./paint";
type V = [number, number, number]; interface Reel { title: string; tint: V; say: string; film: string }
const REELS = JSON.parse(document.getElementById("reels")!.textContent!) as Reel[], RADIUS = 0.1, BALL: V = [92, 97, 107], BEFORE = 0.25, SPEED = 11; // шар подлетает BEFORE секунд: столкновения ещё нет, считать нечего
const $ = <T extends HTMLElement>(id: string) => document.getElementById(id) as T, canvas = $<HTMLCanvasElement>("view"), slider = $<HTMLInputElement>("time");
const round = (() => { const out: number[] = [], n = 20, m = 30, at = (i: number, j: number) => { const a = Math.PI * i / n, b = 2 * Math.PI * j / m; out.push(RADIUS * Math.sin(a) * Math.cos(b), RADIUS * Math.cos(a), RADIUS * Math.sin(a) * Math.sin(b)); }; for (let i = 0; i < n; i++) for (let j = 0; j < m; j++) { at(i, j); at(i + 1, j); at(i + 1, j + 1); at(i, j); at(i + 1, j + 1); at(i, j + 1); } return new Float32Array(out); })();
class Page {
  private film!: Film; private reel!: Reel; private t = -BEFORE; private pace = 1; private going = true; private last = 0; private turn = 2.5; private tilt = 0.2; private far = 2.6; private points = new Float32Array(0); private readonly ball = new Float32Array(3); private mesh = new ArrayBuffer(0); private many = 0; private readonly films = new Map<Reel, Film>();
  constructor(private readonly paint: Paint) { this.pick(0); this.hands(); requestAnimationFrame(t => this.frame(t)); }
  pick(k: number): void {
    const reel = REELS[k]!; let film = this.films.get(reel); if (!film) { film = new Film(Uint8Array.from(atob(reel.film), c => c.charCodeAt(0)).buffer); this.films.set(reel, film); } this.reel = reel; this.film = film; this.points = new Float32Array(3 * film.points); this.many = 3 * film.skins + round.length / 3; this.mesh = new ArrayBuffer(16 * this.many);
    const ink = new Uint8Array(this.mesh), tone = (p: number) => 0.86 + 0.28 * ((p * 0.618034) % 1), dye = (at: number, c: V, k: number) => { for (let i = 0; i < 3; i++) ink[16 * at + 12 + i] = Math.min(255, c[i]! * k); ink[16 * at + 15] = 255; }; for (let s = 0; s < film.skins; s++) for (let c = 0; c < 3; c++) dye(3 * s + c, reel.tint, tone(film.piece[s]!)); for (let v = 3 * film.skins; v < this.many; v++) dye(v, BALL, 1);
    slider.max = String(Math.round((film.length + BEFORE) * 1000)); $("say").textContent = reel.say; this.again();
  }
  again(): void { this.t = -BEFORE; this.play(true); }
  play(on: boolean): void { this.going = on; $("play").textContent = on ? "Пауза" : this.t >= this.film.length ? "Ещё раз" : "Пуск"; }
  press(): void { if (!this.going && this.t >= this.film.length) this.again(); else this.play(!this.going); }
  slow(k: number): void { this.pace = k; }
  seek(ms: number): void { this.t = ms / 1000 - BEFORE; this.play(false); }
  private frame(now: number): void {
    requestAnimationFrame(t => this.frame(t)); const dt = Math.min((now - this.last) / 1000, 0.1); this.last = now;
    if (this.going) { this.t += dt * (this.t < 0 ? 1 : this.pace); if (this.t >= this.film.length) { this.t = this.film.length; this.play(false); } slider.value = String(Math.round((this.t + BEFORE) * 1000)); }
    const f = new Float32Array(this.mesh), { film, points, ball } = this; film.at(Math.max(this.t, 0), points, ball); if (this.t < 0) ball[2]! += SPEED * this.t; for (let v = 0; v < 3 * film.skins; v++) { const p = 3 * film.skin[v]!; f[4 * v] = points[p]!; f[4 * v + 1] = points[p + 1]!; f[4 * v + 2] = points[p + 2]!; } for (let v = 0, o = 3 * film.skins; v < round.length / 3; v++) for (let c = 0; c < 3; c++) f[4 * (o + v) + c] = ball[c]! + round[3 * v + c]!;
    $("clock").textContent = this.t < 0 ? "шар летит" : this.t < 0.02 ? `${(this.t * 1000).toFixed(1).replace(".", ",")} мс` : `${this.t.toFixed(2).replace(".", ",")} с`; this.paint.draw(this.mesh, this.many, this.look());
  }
  private look(): Float32Array {
    const wide = canvas.clientWidth, high = canvas.clientHeight, k = Math.min(devicePixelRatio, 2); canvas.width = Math.round(wide * k); canvas.height = Math.round(high * k); const far = this.far * Math.max(1, 0.8 * high / wide), aim: V = [0, 0.24, 0.2], c = Math.cos(this.tilt), back: V = [Math.sin(this.turn) * c, Math.sin(this.tilt), Math.cos(this.turn) * c], eye = aim.map((v, i) => v + back[i]! * far), z = back.map(v => -v), l = Math.hypot(z[0]!, z[2]!), x = [-z[2]! / l, 0, z[0]! / l], y = [x[1]! * z[2]! - x[2]! * z[1]!, x[2]! * z[0]! - x[0]! * z[2]!, x[0]! * z[1]! - x[1]! * z[0]!];
    const f = 2.4, a = f * high / wide, near = 0.05, q = 30 / (30 - near), dot = (p: number[]) => -(p[0]! * eye[0]! + p[1]! * eye[1]! + p[2]! * eye[2]!); return new Float32Array([x[0]! * a, y[0]! * f, z[0]! * q, z[0]!, x[1]! * a, y[1]! * f, z[1]! * q, z[1]!, x[2]! * a, y[2]! * f, z[2]! * q, z[2]!, dot(x) * a, dot(y) * f, (dot(z) - near) * q, dot(z)]);
  }
  private hands(): void {
    const down = new Map<number, [number, number]>(); let gap = 0; canvas.addEventListener("pointerdown", e => { canvas.setPointerCapture(e.pointerId); down.set(e.pointerId, [e.clientX, e.clientY]); gap = 0; });
    canvas.addEventListener("pointermove", e => { const p = down.get(e.pointerId); if (!p) return; const dx = e.clientX - p[0], dy = e.clientY - p[1]; down.set(e.pointerId, [e.clientX, e.clientY]); if (down.size === 2) { const [a, b] = [...down.values()] as [[number, number], [number, number]], g = Math.hypot(a[0] - b[0], a[1] - b[1]); if (gap) this.zoom(gap / g); gap = g; } else { this.turn -= dx * 0.008; this.tilt = Math.max(0.03, Math.min(1.3, this.tilt + dy * 0.006)); } });
    for (const n of ["pointerup", "pointercancel"] as const) canvas.addEventListener(n, e => down.delete(e.pointerId)); canvas.addEventListener("wheel", e => { e.preventDefault(); this.zoom(Math.exp(e.deltaY * 0.001)); }, { passive: false });
  }
  private zoom(k: number): void { this.far = Math.max(0.8, Math.min(6, this.far * k)); }
}
async function start(): Promise<void> {
  const a = await navigator.gpu?.requestAdapter({ powerPreference: "high-performance" }); if (!a) throw new Error("здесь нет WebGPU"); const gpu = await a.requestDevice(); void gpu.lost.then(() => { $("say").textContent = "Видеокарта отключилась, обновите страницу."; });
  $("stuff").replaceChildren(...REELS.map((r, k) => Object.assign(document.createElement("button"), { value: String(k), textContent: r.title, ariaPressed: String(k === 0) }))); const page = new Page(new Paint(gpu, canvas));
  const choose = (id: string, act: (v: number) => void) => $(id).addEventListener("click", e => { const b = (e.target as HTMLElement).closest("button"); if (!b) return; for (const o of $(id).querySelectorAll("button")) o.ariaPressed = String(o === b); act(Number(b.value)); });
  choose("stuff", v => page.pick(v)); choose("slow", v => { page.slow(v); page.again(); }); $("play").addEventListener("click", () => page.press()); slider.addEventListener("input", () => page.seek(Number(slider.value))); Object.assign(globalThis, { bench: { page, gpu } });
}
start().catch((e: unknown) => { $("say").textContent = `Не получилось: ${e instanceof Error ? e.message : e}`; });
