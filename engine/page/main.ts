import { Camera, along, dot, sub } from "../math/camera";
import { Pipes, Solver, type Audit } from "../ways/gpu/solver";
import { Painter } from "../view/painter";
import { SUBSTANCES } from "../matter/substances";
import { LIGHTS } from "../matter/lights";
import { warmthOf } from "../ways/gpu/solver";
import { calm, forge, maze, pot, wave, type Case, type Scene, type Top, type Vec3 } from "../world/scene";

const SIZES = [30_000, 60_000, 120_000, 250_000, 500_000];
/** Тяжесть для любой сцены: ровная или от тел. Тело стоит в долях размера сцены (x) и собирает свою долю жидкости (share);
 * сила такая, чтобы на поверхности собранного шара тянуло как на Земле, – в баке и в кастрюле одинаково. */
const PULLS: Record<string, { even: number; bodies: { x: number; share: number }[] }> = {
  "Земля": { even: 9.81, bodies: [] }, "Луна": { even: 1.62, bodies: [] }, "Невесомость": { even: 0, bodies: [] },
  "К центру": { even: 0, bodies: [{ x: 0.5, share: 1 }] },
  "Две точки": { even: 0, bodies: [{ x: 0.25, share: 0.5 }, { x: 0.75, share: 0.5 }] },
};
/** Сколько тепла идёт через дно, Вт/м². Домашняя конфорка – примерно средний. */
const FIRES: Record<string, number> = { "Слабый огонь": 10_000, "Средний огонь": 25_000, "Сильный огонь": 80_000 };
const TOPS: Record<string, Top> = { "Холодная крышка": "lid", "Сетка сверху": "mesh", "Верх открыт": "open" };
const CASES: Record<string, Case> = { "Растопить": "melt", "Заморозить": "freeze", "Окунуть холодное": "dip", "Налить на холодное": "pour", "Бросить кусок": "drop" };
/** Положения бегунка: во сколько раз время мира идёт быстрее настоящего. Быстрее – значит больше счёта за кадр, а не крупнее шаг. */
const PACES = [0, 0.1, 0.25, 0.5, 1, 2, 3, 4];
const TITLES = { wave: "Волна", calm: "Покой", pot: "Кипение", void: "Вакуум", forge: "Застывание", maze: "Лабиринт" };
/** Где туман и пар: их видно в темноте под лампой, на белом небе – нет. */
const DARK = ["pot", "void"];
/** Точек в картинке: сначала столько; не успевает – меньше. На физику это не влияет. */
const PIXELS = [1.4e6, 0.9e6, 0.6e6, 0.4e6];
const $ = <T extends HTMLElement>(id: string) => document.getElementById(id) as T;
const say = (text: string) => { $("say").textContent = text; };
const number = (n: number, digits = 0) => n.toLocaleString("ru", { maximumFractionDigits: digits, minimumFractionDigits: digits });

function panel(title: string, rows: string[], table?: string[][]): void {
  const box = $("panel");
  box.replaceChildren();
  const add = (tag: string, text: string, to: HTMLElement = box) => { const e = document.createElement(tag); e.textContent = text; to.append(e); return e; };
  add("h1", title);
  if (table) {
    const t = add("table", "");
    table.forEach((row, i) => { const r = add("tr", "", t); row.forEach(c => add(i ? "td" : "th", c, r)); });
  }
  rows.forEach(r => add("p", r));
  const close = add("button", "Закрыть") as HTMLButtonElement;
  close.onclick = () => { box.hidden = true; box.dispatchEvent(new Event("close")); };
  box.hidden = false;
}

async function start(): Promise<void> {
  if (!navigator.gpu) throw new Error("Браузер не даёт странице видеокарту (WebGPU). На iPhone нужна iOS 26 или новее.");
  const adapter = await navigator.gpu.requestAdapter({ powerPreference: "high-performance" });
  if (!adapter) throw new Error("WebGPU есть, но видеокарта не нашлась.");
  const gpu = await adapter.requestDevice();
  gpu.lost.then(l => say(`Видеокарта отключилась: ${l.message || l.reason}. Обновите страницу.`));
  gpu.onuncapturederror = e => { console.error(e.error.message); say(`Ошибка видеокарты: ${e.error.message.slice(0, 240)}`); };

  const canvas = $<HTMLCanvasElement>("view"), context = canvas.getContext("webgpu")!;
  const format = navigator.gpu.getPreferredCanvasFormat();
  context.configure({ device: gpu, format, alphaMode: "opaque" });
  const pipes = new Pipes(gpu), painter = new Painter(gpu, context, format);
  const camera = new Camera([0, 0, 0], 3, 0, 0);

  let which: "wave" | "calm" | "maze" | "pot" | "void" | "forge" = "wave", many = 120_000, solver!: Solver, frames = 0, measuring = false, pace = 1, owed = 0;
  /** Новая сцена – подробность картинки подбирается заново. */
  let fresh = () => {};

  const weigh = (scene: Scene) => {
    const { even, bodies } = PULLS[$<HTMLSelectElement>("pull").value]!;
    const at = (k: number, part: number) => scene.cells[k]! * scene.size * part;
    scene.gravity = [0, -even, 0];
    // Без ровной тяжести вода улетела бы за край мира: закрываем верх сеткой.
    if (which !== "pot" && which !== "void" && which !== "forge") scene.mesh = even === 0;
    const volume = scene.capacity / scene.rest * scene.size ** 3, radius = (share: number) => Math.cbrt(3 * volume * share / (4 * Math.PI));
    scene.pulls = bodies.map(b => ({ at: [at(0, b.x), at(1, 0.5), at(2, 0.5)], strength: 9.81 * radius(b.share) ** 2 }));
  };
  /** Ставит источник на место, выбранное в меню. */
  const shine = () => { const light = LIGHTS[$<HTMLSelectElement>("light").selectedIndex]!; painter.lamp = { light, at: Painter.place(light, solver.scene) }; };
  const build = (scene: Scene, keepLook = false) => {
    solver?.free();
    solver = new Solver(gpu, pipes, scene);
    painter.show(scene, solver); shine();
    frames = 0; owed = 0; fresh();
    if (!keepLook) { camera.look = scene.look; camera.distance = scene.distance; camera.turn = scene.turn; camera.tilt = scene.tilt; }
  };
  const open = (name: typeof which, keepLook = false) => {
    if (which !== name || !solver) $<HTMLSelectElement>("light").selectedIndex = DARK.includes(name) ? 1 : 0;
    which = name; $("title").textContent = TITLES[name];
    for (const n of ["wave", "calm", "pot", "void", "forge", "maze"]) $(n).setAttribute("aria-pressed", String(n === name));
    $("many").parentElement!.hidden = name !== "wave" && name !== "calm"; $("what").parentElement!.hidden = name !== "pot" && name !== "void" && name !== "forge"; $("case").parentElement!.hidden = name !== "forge";
    $("fire").parentElement!.hidden = name !== "pot"; $("top").parentElement!.hidden = name !== "pot" && name !== "void"; $("dry").parentElement!.hidden = name !== "void";
    const top = TOPS[$<HTMLSelectElement>("top").value]!;
    const what = SUBSTANCES[$<HTMLSelectElement>("what").selectedIndex]!;
    const scene = name === "maze" ? maze(7) : name === "forge" ? forge(what, CASES[$<HTMLSelectElement>("case").value]!) : name === "pot" ? pot(what, 1, what.boils - 1.5, FIRES[$<HTMLSelectElement>("fire").value]!, top) : name === "void" ? pot({ ...what, volatile: Number($<HTMLSelectElement>("dry").value) }, 0, 293, 0, top) : name === "calm" ? calm(many) : wave(many);
    weigh(scene); build(scene, keepLook);
  };
  let detail = 0;
  const resize = () => {
    const w = innerWidth, h = innerHeight, k = Math.min(devicePixelRatio || 1, Math.sqrt(PIXELS[detail]! / (w * h)));
    canvas.width = Math.max(1, Math.round(w * k)); canvas.height = Math.max(1, Math.round(h * k));
    camera.aspect = w / h;
    painter.size(canvas.width, canvas.height);
  };
  const live = () => {
    const more = solver.scene.pour(frames++);
    if (more) solver.add(more);
  };

  // Замер в обычном ритме: видеокарте всегда есть что делать. Если ждать после каждого кадра, телефон сбавляет её скорость.
  const IN_FLIGHT = 3;
  const time = async (n: number, each: (e: GPUCommandEncoder) => void) => {
    const queue: Promise<undefined>[] = [];
    const go = () => { const e = gpu.createCommandEncoder(); each(e); gpu.queue.submit([e.finish()]); queue.push(gpu.queue.onSubmittedWorkDone()); };
    const turn = async (count: number) => { for (let i = 0; i < count; i++) { go(); if (queue.length > IN_FLIGHT) await queue.shift(); } };
    await turn(Math.ceil(n / 2));
    const t = performance.now();
    await turn(n);
    const spent = performance.now() - t;
    await Promise.all(queue);
    return spent / n;
  };
  const measure = async () => {
    measuring = true; $("panel").hidden = true;
    const table = [["Частиц", "Счёт, мс", "С картинкой, мс", "Кадров/с"]];
    let best = 0;
    for (const n of SIZES) {
      say(`Замер: ${number(n)} частиц…`);
      build(wave(n), true);
      const count = await time(60, e => solver.frame(e));
      const whole = await time(60, e => { solver.frame(e); painter.draw(e, camera, solver.count); });
      const rate = 1000 / whole;
      table.push([number(n), number(count, 1), number(whole, 1), rate > 60 ? "60" : number(rate)]);
      if (rate >= 58) best = n;
      if (count > 120) break;
    }
    panel("Замер", [
      best ? `Плавно тянет ${number(best)} частиц.` : "Плавно (60 кадров) не тянет даже самое малое число.",
      `Окно ${canvas.width}×${canvas.height}.`,
      "Пришлите снимок этого экрана.",
    ], table);
    measuring = false;
    open(which, true);
  };

  // Один палец толкает жидкость, два поворачивают и приближают.
  const fingers = new Map<number, { x: number; y: number }>();
  let last: { at: Vec3; t: number } | null = null;
  const toward = (e: PointerEvent): Vec3 => { const d = camera.ray(e.clientX / innerWidth * 2 - 1, 1 - e.clientY / innerHeight * 2), l = Math.hypot(...d); return d.map(q => q / l) as Vec3; };
  const touch = (e: PointerEvent): Vec3 => {
    const d = camera.ray(e.clientX / innerWidth * 2 - 1, 1 - e.clientY / innerHeight * 2);
    return along(camera.eye, d, dot(sub(camera.look, camera.eye), camera.forward) / dot(d, camera.forward));
  };
  /** Что держит палец: насколько он промахнулся мимо середины бруска. */
  let grabbed: Vec3 | null = null;
  /** Точка под пальцем на той же глубине, что и at. */
  const beside = (e: PointerEvent, at: Vec3): Vec3 => { const d = toward(e); return along(camera.eye, d, dot(sub(at, camera.eye), camera.forward) / dot(d, camera.forward)); };
  /** Попал ли палец в брусок, с запасом в сантиметр. */
  const hits = (e: PointerEvent): boolean => {
    const { hold } = solver; if (!hold) return false;
    const d = toward(e), near = [0, 1, 2].map(a => { const one = (hold.at[a]! - hold.half[a]! - 0.01 - camera.eye[a]!) / d[a]!, two = (hold.at[a]! + hold.half[a]! + 0.01 - camera.eye[a]!) / d[a]!; return [Math.min(one, two), Math.max(one, two)]; });
    return Math.max(...near.map(n => n[0]!)) < Math.min(...near.map(n => n[1]!));
  };
  /** Попал ли палец в фонарь: пятно не меньше, чем подушечка пальца на экране. */
  const lights = (e: PointerEvent): boolean => {
    const at = painter.lamp?.at; if (!at) return false;
    const to = sub(at, camera.eye), d = toward(e), t = dot(to, d);
    return t > 0 && Math.hypot(...sub(to, along([0, 0, 0], d, t))) < Math.max(painter.lamp!.light.radius * 1.3, t * camera.lens * 50 / innerHeight);
  };
  let carried: Vec3 | null = null;
  const release = () => { last = null; solver.hand = null; grabbed = null; carried = null; };
  canvas.onpointerdown = e => { canvas.setPointerCapture(e.pointerId); fingers.set(e.pointerId, { x: e.clientX, y: e.clientY }); release(); if (fingers.size !== 1 || e.button !== 0) return; if (lights(e)) carried = sub(painter.lamp!.at!, beside(e, painter.lamp!.at!)); else if (hits(e)) grabbed = sub(solver.hold!.at, beside(e, solver.hold!.at)); };
  canvas.onpointerup = canvas.onpointercancel = e => { fingers.delete(e.pointerId); release(); };
  canvas.onpointermove = e => {
    const f = fingers.get(e.pointerId);
    if (!f) return;
    const dx = e.clientX - f.x, dy = e.clientY - f.y, turning = fingers.size > 1 || e.buttons === 2 || e.shiftKey;
    if (turning) {
      const other = [...fingers.entries()].find(([id]) => id !== e.pointerId)?.[1];
      if (other) {
        const was = Math.hypot(f.x - other.x, f.y - other.y), now = Math.hypot(e.clientX - other.x, e.clientY - other.y);
        if (was > 20 && now > 20) camera.distance = Math.min(8, Math.max(0.15, camera.distance * was / now));
      }
      camera.turn -= dx * 0.005; camera.tilt = Math.min(1.5, Math.max(-0.02, camera.tilt + dy * 0.004));
      release();
    } else if (carried && painter.lamp?.at) {
      const { lamp } = painter, to = along(beside(e, lamp.at!), carried, 1); lamp.at = [to[0], Math.max(to[1], lamp.light.radius), to[2]];
    } else if (grabbed && solver.hold) {
      const { hold } = solver, to = along(beside(e, hold.at), grabbed, 1);
      hold.to = to.map((v, a) => Math.min(hold.high[a]!, Math.max(hold.low[a]!, v))) as Vec3;
    } else {
      const at = touch(e), t = performance.now();
      // Рука: в баке 20 см в поперечнике, в кастрюле 8. Воду разгоняет не быстрее 25 м/с², ртуть – в 13 раз слабее.
      const wide = Math.min(...solver.scene.cells) * solver.scene.size, fast = Math.min(4, wide * 6);
      if (last && t > last.t) {
        const v = sub(at, last.at).map(d => Math.max(-fast, Math.min(fast, d / Math.max(0.008, (t - last!.t) / 1000)))) as Vec3;
        solver.hand = { at, speed: v, radius: Math.max(0.04, 3 * solver.scene.size), way: toward(e), force: 25_000 };
      }
      last = { at, t };
    }
    f.x = e.clientX; f.y = e.clientY;
  };
  canvas.oncontextmenu = e => e.preventDefault();
  canvas.addEventListener("wheel", e => { camera.distance = Math.min(8, Math.max(0.15, camera.distance * Math.exp(e.deltaY * 0.001))); }, { passive: true });

  const list = $<HTMLSelectElement>("many");
  for (const n of SIZES) list.add(new Option(`${number(n / 1000)} тыс.`, String(n), n === many, n === many));
  const pull = $<HTMLSelectElement>("pull");
  for (const name of Object.keys(PULLS)) pull.add(new Option(name));
  pull.onchange = () => weigh(solver.scene);
  list.onchange = () => { many = Number(list.value); open(which, true); };
  const what = $<HTMLSelectElement>("what");
  for (const { name } of SUBSTANCES) what.add(new Option(name));
  what.onchange = () => open(which, true);
  const fire = $<HTMLSelectElement>("fire");
  for (const [name, watts] of Object.entries(FIRES)) fire.add(new Option(name, name, watts === 25_000, watts === 25_000));
  fire.onchange = () => open(which, true);
  const kase = $<HTMLSelectElement>("case");
  for (const name of Object.keys(CASES)) kase.add(new Option(name));
  kase.onchange = () => open(which); $("forge").onclick = () => open("forge");
  const top = $<HTMLSelectElement>("top");
  for (const name of Object.keys(TOPS)) top.add(new Option(name));
  top.onchange = () => open(which, true); $("dry").onchange = () => open(which, true);
  // В кастрюле крышка собирает пар. В вакууме пар должен уходить, иначе давление сразу вырастет и кипение кончится.
  $("pot").onclick = () => { top.value = "Верх открыт"; open("pot"); }; $("void").onclick = () => { top.value = "Сетка сверху"; open("void"); };
  const light = $<HTMLSelectElement>("light"), speed = $<HTMLInputElement>("speed");
  for (const { name } of LIGHTS) light.add(new Option(name));
  light.onchange = shine;
  speed.max = String(PACES.length - 1); speed.value = String(PACES.indexOf(1));
  speed.oninput = () => { pace = PACES[Number(speed.value)]!; $("pace").textContent = pace ? `×${number(pace, 2).replace(/,?0+$/, "")}` : "пауза"; };
  const menu = (shown: boolean) => { $("menu").hidden = !shown; $("more").setAttribute("aria-expanded", String(shown)); };
  $("more").onclick = () => menu($("menu").hidden); $("shut").onclick = () => menu(false);
  $("wave").onclick = () => open("wave"); $("calm").onclick = () => open("calm"); $("maze").onclick = () => open("maze"); $("again").onclick = () => open(which, true);
  $("measure").onclick = async () => {
    const all = [...document.querySelectorAll<HTMLButtonElement | HTMLSelectElement>("#bar :is(button,input),#menu :is(button,select)")];
    all.forEach(b => { b.disabled = true; }); menu(false);
    try { await measure(); } catch (e) { measuring = false; say(String(e)); }
    all.forEach(b => { b.disabled = false; });
  };
  addEventListener("resize", resize);
  resize(); open("wave");

  /** Двигает мир на кадр экрана: медленнее – меньшим куском, быстрее – несколькими кадрами мира. */
  const advance = (e: GPUCommandEncoder) => {
    if (pace >= 1) { for (let k = 0; k < pace; k++) { live(); solver.frame(e); } return; }
    if (pace > 0) { owed += pace; if (owed >= 1) { owed -= 1; live(); } solver.frame(e, pace); }
  };
  /** Раз в две секунды: не успевает – берёт картинку грубее; не помогло – значит, дело не в картинке, и возвращает как было. */
  let judged = 0, before = 0, settled = false;
  fresh = () => { judged = 0; before = 0; settled = false; };
  const suit = (t: number) => {
    if (settled || pace > 1 || t - judged < 2000) return;
    if (judged && before && beat > before * 0.93) { detail--; settled = true; resize(); }
    else if (judged && beat > 19 && detail < PIXELS.length - 1) { before = beat; detail++; resize(); }
    else before = 0;
    judged = t;
  };
  let flying = 0, beat = 0, shown = 0, was = performance.now();
  const loop = () => {
    requestAnimationFrame(loop);
    if (flying > 1 || measuring || document.hidden) return;
    const t = performance.now(), e = gpu.createCommandEncoder();
    advance(e); painter.draw(e, camera, solver.count);
    if (solver.hand && last && t - last.t > 60) solver.hand = null;
    gpu.queue.submit([e.finish()]); flying++;
    beat += (Math.min(t - was, 500) - beat) * 0.1; was = t; suit(t);
    gpu.queue.onSubmittedWorkDone().then(() => { flying--; });
    if (t - shown > 400) { shown = t; say(`${number(solver.count)} частиц · ${number(1000 / beat)} кадров/с${state}`); }
  };
  // Раз в секунду – сверка книги: средняя температура, сколько осталось и не пропало ли что-нибудь.
  let state = "", asking = false, whose: Solver | null = null, first: number[] = [], book = false;
  const HOMES = ["Жидкость", "Газ", "Стенки", "Плёнка", "Туман", "Снаружи"];
  const sum = (a: Audit) => a.given.map((g, k) => a.homes.reduce((s, h) => s + h[k]!, 0) - g);
  const ask = async () => {
    if (asking || measuring || document.hidden) return;
    asking = true;
    const { scene } = solver, from = solver, a = await solver.audit(), now = sum(a);
    asking = false;
    if (from !== solver) return;
    if (whose !== solver) { whose = solver; first = now; }
    const kg = scene.kinds.reduce((s, _, k) => s + scene.pours[k]! * a.homes[0]![k]!, 0), t = warmthOf(scene.kinds, a.homes[0]!);
    state = which === "pot" || which === "void" || which === "forge" ? scene.grip ? " · брусок можно вести пальцем" : ` · ${number(t - 273.15, 1)} °C · ${number(kg, 2)} кг` : "";
    if (!book) return;
    const grams = (v: number) => number(v * 1000, Math.abs(v) < 0.1 ? 3 : 1), kilo = (v: number) => number(v / 1000, 1);
    panel("Книга учёта", [
      "Сумма по всем местам вместе с ушедшим наружу. «Пропало» должно быть около нуля.",
    ], [["", ...scene.kinds.map(k => `${k.name}, г`), "Тепло, кДж"],
      ...HOMES.map((n, i) => [n, ...scene.kinds.map((_, k) => grams(a.homes[i]![k]!)), kilo(a.homes[i]![8]!)]),
      ["Пропало", ...scene.kinds.map((_, k) => grams(first[k]! - now[k]!)), kilo(first[8]! - now[8]!)]]);
  };
  $("panel").addEventListener("close", () => { book = false; });
  $("book").onclick = () => { menu(false); book = !book; if (book) ask().catch(e => say(String(e))); else $("panel").hidden = true; };
  setInterval(() => { ask().catch(() => { asking = false; }); }, 1000);
  // Для проверок: шагать и читать места частиц.
  Object.assign(globalThis, { bench: { hand: (h: Solver["hand"]) => { solver.hand = h; }, lead: (to: Vec3) => { solver.hold!.to = to; }, calm, wave, pot, forge, SUBSTANCES,
    stop: () => { measuring = true; }, open,
    many: (n: number) => { many = n; },
    async run(n: number, part = 1) { for (let i = 0; i < n; i++) { live(); const e = gpu.createCommandEncoder(); solver.frame(e, part); gpu.queue.submit([e.finish()]); if (i % 4 === 3) await gpu.queue.onSubmittedWorkDone(); } },
    async draw() {
      const { width, height } = canvas, row = Math.ceil(width * 4 / 256) * 256;
      const sheet = gpu.createTexture({ size: [width, height], format, usage: GPUTextureUsage.RENDER_ATTACHMENT | GPUTextureUsage.COPY_SRC });
      const out = gpu.createBuffer({ size: row * height, usage: GPUBufferUsage.COPY_DST | GPUBufferUsage.MAP_READ });
      const e = gpu.createCommandEncoder();
      painter.draw(e, camera, solver.count, sheet);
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
    async read(from: "place" | "room" | "flow" | "motion" | "mixes" | "store" | "seen" | "wind" | "lift" | "clump" = "place") {
      const source = solver[from], size = from === "place" ? solver.count * 16 : source.size, out = gpu.createBuffer({ size, usage: GPUBufferUsage.COPY_DST | GPUBufferUsage.MAP_READ });
      const e = gpu.createCommandEncoder(); e.copyBufferToBuffer(source, 0, out, 0, size); gpu.queue.submit([e.finish()]);
      await out.mapAsync(GPUMapMode.READ); const a = Array.from(new (from === "clump" ? Int32Array : Float32Array)(out.getMappedRange())); out.destroy(); return a;
    },
    light: (n: number) => { $<HTMLSelectElement>("light").selectedIndex = n; shine(); }, camera, painter,
    audit: () => solver.audit(), scene: () => solver.scene, build,
    pull: (g: Vec3, pulls: Scene["pulls"] = []) => { solver.scene.gravity = g; solver.scene.pulls = pulls; solver.scene.mesh = !g[1]; },
  } });
  requestAnimationFrame(loop);
}

start().catch(e => { say(""); panel("Не запустилось", [e instanceof Error ? e.message : String(e), navigator.userAgent, "Пришлите снимок этого экрана."]); });
