// Замер: один и тот же удар на процессоре и на видеокарте. Отскок сверяем: видеокарта обязана считать то же самое.
import binary from "../../../build/bench.wasm";
import code from "./blow.wgsl";
import { Card, Trouble } from "./card.ts";

interface Core { memory: WebAssembly.Memory; __wasm_call_ctors(): void; open(kind: number, speed: number): void; run(steps: number): number; speed(e: number): number; flowed(): number; count(what: number): number; data(): number; hand(what: number): number }
interface Row { bodies: number; size: number; chunk: number; steps: number; ms: number; speed: number; flowed: number }

/** Один удар: начальное состояние пары и ответ процессора. */
class Sample {
  readonly count: number[]; readonly given: Float32Array[]; readonly ms: number; readonly speed: number; readonly flowed: number;
  constructor(core: Core, kind: number, readonly steps: number) {
    core.open(kind, 10);
    this.count = [0, 1, 2, 3, 4].map((k) => core.count(k));
    this.given = [0, 1, 2, 3, 4, 5].map((k) => { const n = core.hand(k); return new Float32Array(core.memory.buffer, core.data(), n).slice(); });
    core.run(20); core.open(kind, 10);  // прогрев
    const t = performance.now(); core.run(steps); this.ms = performance.now() - t;
    this.speed = core.speed(0); this.flowed = core.flowed();
  }
}
let core: Core;
async function sample(kind: number, steps: number): Promise<Sample> {
  if (!core) { core = (await WebAssembly.instantiate(binary as unknown as BufferSource, {})).instance.exports as unknown as Core; core.__wasm_call_ctors(); }
  return new Sample(core, kind, steps);
}

/** Способ запуска: phased – каждая фаза шага отдельной программой, together – группа делает шаги подряд. chunk – шагов за одну отправку. */
interface Way { phased: boolean; size: number; chunk: number }
const shown = (w: Way): string => `${w.phased ? "по фазам" : "всё вместе"}, группа ${w.size}`;
const phases = [["sags", 1], ["answers", 0], ["holds_", 1], ["scouts", 3], ["touches", 2], ["moves", 0]] as const;  // имя и чего столько, сколько потоков (Sample.count)
const shelves: GPUBufferBindingType[] = ["read-only-storage", "storage", "read-only-storage", "storage", "read-only-storage", "read-only-storage", "storage", "storage", "uniform"];
type Built = Awaited<ReturnType<Card["programs"]>>;
async function build(card: Card, s: Sample, way: Way): Promise<Built> {
  const [BLOCKS, SEAMS, SKINS, PATCHES, PLANES] = s.count;
  const head = Object.entries({ BLOCKS, SEAMS, SKINS, PATCHES, PLANES, SIZE: way.size, STEPS: way.chunk }).map(([k, v]) => `const ${k} = ${v}u;`).join(" ") + "\n";
  return card.programs(shown(way), head + code, way.phased ? phases.map(([name]) => name) : ["together"], shelves);
}

async function measure(card: Card, s: Sample, built: Built, way: Way, pairs: number): Promise<Row> {
  const { gpu } = card, { size, chunk } = way, at = `${shown(way)}, пар ${pairs}`, mine: GPUBuffer[] = [];
  const keep = (b: GPUBuffer): GPUBuffer => { mine.push(b); return b; };
  const many = (one: Float32Array, more = 0): GPUBuffer => { const b = keep(gpu.createBuffer({ size: one.byteLength * pairs, usage: GPUBufferUsage.STORAGE | more, mappedAtCreation: true })), all = new Uint8Array(b.getMappedRange()), bytes = new Uint8Array(one.buffer); for (let k = 0; k < pairs; k++) all.set(bytes, k * bytes.length); b.unmap(); return b; };
  const empty = (bytes: number): GPUBuffer => keep(gpu.createBuffer({ size: bytes * pairs, usage: GPUBufferUsage.STORAGE }));
  const [blocks, seams, skins, patches] = s.count as [number, number, number, number], [still, state, seam, flat, skin, tie] = s.given as [Float32Array, Float32Array, Float32Array, Float32Array, Float32Array, Float32Array];
  try {
    const { live, all } = await card.step(`память, ${at}`, () => {
      const live = many(state, GPUBufferUsage.COPY_SRC), join = keep(gpu.createBuffer({ size: tie.byteLength, usage: GPUBufferUsage.UNIFORM, mappedAtCreation: true }));
      new Float32Array(join.getMappedRange()).set(tie); join.unmap();
      return { live, all: [many(still), live, many(seam), empty(seams * 240), many(flat), many(skin), empty(skins * 48), empty((blocks * 12 + 1 + patches * 3) * 4), join] };
    });
    const group = await card.step(`полки, ${at}`, () => gpu.createBindGroup({ layout: built.layout, entries: all.map((buffer, binding) => ({ binding, resource: { buffer } })) }));
    // Порции отправляем подряд и ждём один раз: ожидание после каждой мерило бы дорогу туда и обратно, а не счёт.
    const ms = await card.step(`счёт, ${at}, ${s.steps} шагов по ${chunk}`, async () => {
      const from = performance.now();
      for (let done = 0; done < s.steps; done += chunk) {
        const encoder = gpu.createCommandEncoder(), pass = encoder.beginComputePass();
        pass.setBindGroup(0, group);
        if (!way.phased) { pass.setPipeline(built.made[0]!); pass.dispatchWorkgroups(pairs); }
        else for (let k = 0; k < chunk; k++) phases.forEach(([, what], i) => { pass.setPipeline(built.made[i]!); pass.dispatchWorkgroups(Math.ceil(pairs * s.count[what]! / size)); });
        pass.end(); gpu.queue.submit([encoder.finish()]);
      }
      await gpu.queue.onSubmittedWorkDone(); return performance.now() - from;
    });
    const read = keep(gpu.createBuffer({ size: live.size, usage: GPUBufferUsage.MAP_READ | GPUBufferUsage.COPY_DST }));
    await card.step(`чтение ответа, ${at}`, () => { const encoder = gpu.createCommandEncoder(); encoder.copyBufferToBuffer(live, 0, read, 0, live.size); gpu.queue.submit([encoder.finish()]); return read.mapAsync(GPUMapMode.READ); });
    const now = new Float32Array(read.getMappedRange()), whose = new Int32Array(still.buffer), wide = still.length / blocks, stride = state.length / blocks, last = (pairs - 1) * state.length;
    let mass = 0, gone = 0, flowed = 0;
    for (let k = 0; k < blocks; k++) { const m = still[k * wide + 3]!; flowed += m * now[last + k * stride + 3]!; if (whose[k * wide + 19] === 0) mass += m, gone += m * now[last + k * stride + 4]!; }
    return { bodies: pairs * 2, size, chunk, steps: s.steps, ms, speed: gone / mass, flowed };
  } finally { for (const b of mine) b.destroy(); }
}

type Result = Row & { way: string };
interface Answer { notes: string[]; rows: Result[]; cpu: { ms: number; speed: number } }
/** Каждый способ запуска на каждом числе пар. Какой быстрее, зависит и от карты, и от нагрузки, поэтому не гадаем, а меряем. Не заработал – причина в notes, остальные продолжают. */
async function bench(kind: number, steps: number, counts: number[], chunk = 10, seen: (a: Answer) => void = () => {}): Promise<Answer> {
  let card = await Card.open(); const s = await sample(kind, steps), answer: Answer = { notes: [card.name], rows: [], cpu: { ms: s.ms, speed: s.speed } };
  for (const phased of [true, false]) for (const size of [64, 128, 256]) {  // «всё вместе» последним: на iPhone этот способ теряет видеокарту
    if (!card.allows(size)) continue;
    const way = { phased, size, chunk };
    try {
      const built = await build(card, s, way);
      for (const pairs of counts) {
        const row = await measure(card, s, built, way, pairs);
        if (!(Math.abs(row.flowed - s.flowed) <= 0.01 * s.flowed + 1e-6)) throw new Trouble(`${shown(way)}, пар ${pairs}: считает не то, утекло ${row.flowed} вместо ${s.flowed}`);
        answer.rows.push({ ...row, way: shown(way) });
      }
      answer.notes.push(`${shown(way)}: ${counts.map((n) => `${n * 2} тел – ${answer.rows.find((r) => r.bodies === n * 2 && r.way === shown(way))!.ms.toFixed(0)} мс`).join(", ")}`);
      seen(answer);
    } catch (e) {
      answer.notes.push(e instanceof Error ? e.message : String(e)); seen(answer);
      if (card.lost) card = await Card.open();
      break;  // большая группа требует ещё больше: дальше этим способом не пробуем
    }
  }
  card.close();
  return answer;
}
const best = (a: Answer, bodies: number): Result | undefined => a.rows.filter((r) => r.bodies === bodies).sort((x, y) => x.ms - y.ms)[0];
const report = async (): Promise<string> => JSON.stringify(await bench(0, 300, [1, 10, 100]).catch((e: unknown) => String(e)), null, 1);
Object.assign(globalThis, { bench, report });

// Для человека: одна кнопка, один ответ и подробности, которые можно прислать.
const button = document.getElementById("go") as HTMLButtonElement, answer = document.getElementById("answer")!, details = document.getElementById("notes")!;
const counts = [1, 10, 100];
const show = (a: Answer): void => {
  details.textContent = a.notes.join("\n");
  const rows = counts.map((n) => best(a, n * 2)).filter((r) => r !== undefined);
  answer.innerHTML = rows.length ? `<table><tr><th>Тел сразу</th><th>Процессор, мс</th><th>Видеокарта, мс</th></tr>${rows.map((r) => `<tr><td>${r.bodies}</td><td>${(a.cpu.ms * r.bodies / 2).toFixed(0)}</td><td>${r.ms.toFixed(0)}<br><small>${r.way}</small></td></tr>`).join("")}</table><p>Отскок: процессор ${Math.abs(a.cpu.speed).toFixed(3)}, видеокарта ${Math.abs(rows.at(-1)!.speed).toFixed(3)} м/с</p>` : "<p>Пока ни один способ не заработал. Причина – ниже.</p>";
};
button.onclick = async () => {
  button.disabled = true; answer.textContent = "Считаю, до минуты…"; details.textContent = "";
  await new Promise((r) => setTimeout(r, 50));
  try { show(await bench(0, 300, counts, 10, show)); } catch (e) { answer.textContent = "Не вышло"; details.textContent = e instanceof Error ? e.message : String(e); }
  button.disabled = false; button.textContent = "Ещё раз";
};
