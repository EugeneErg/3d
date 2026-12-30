// Замер: один и тот же удар на процессоре и на видеокарте, 2, 20, 200 тел и дальше. Отскок сверяем: видеокарта должна считать то же самое.
import binary from "../../../build/bench.wasm";
import code from "./blow.wgsl";

interface Core { memory: WebAssembly.Memory; __wasm_call_ctors(): void; open(kind: number, speed: number): void; run(steps: number): number; speed(e: number): number; flowed(): number; count(what: number): number; data(): number; hand(what: number): number }
// Каждый шаг назван: ошибку видеокарта отдаёт позже и без имени, поэтому ловим её сразу за шагом.
class Trouble extends Error {}
async function named<T>(gpu: GPUDevice, name: string, make: () => T | Promise<T>): Promise<T> {
  const kinds = ["validation", "out-of-memory", "internal"] as const;
  for (const k of kinds) gpu.pushErrorScope(k);
  let made: T, thrown: unknown;
  try { made = await make(); } catch (e) { thrown = e; }
  for (const k of [...kinds].reverse()) { const e = await gpu.popErrorScope().catch(() => null); if (e) throw new Trouble(`${name} (${k}): ${gist(e.message)}`); }
  if (thrown) throw new Trouble(`${name}: ${gist(thrown instanceof Error ? thrown.message : String(thrown))}`);
  return made!;
}
/** Safari кладёт в ошибку весь текст программы; суть – в строке со словом error. */
const gist = (whole: string): string => { const at = whole.search(/program_source:\d+:\d+: error/); return (at < 0 ? whole : whole.slice(at)).slice(0, 700); };
const say = (s: string): void => { document.body.append(Object.assign(document.createElement("pre"), { textContent: s })); console.log(s); };

async function bench(kinds: { name: string; kind: number; steps: number }[], counts: number[], sizes: number[], chunk: number): Promise<unknown> {
  const core = (await WebAssembly.instantiate(binary as unknown as BufferSource, {})).instance.exports as unknown as Core;
  core.__wasm_call_ctors();
  const adapter = await navigator.gpu?.requestAdapter({ powerPreference: "high-performance" });
  if (!adapter) throw new Error("Нет WebGPU");
  const gpu = await adapter.requestDevice({ requiredLimits: { maxStorageBufferBindingSize: adapter.limits.maxStorageBufferBindingSize, maxBufferSize: adapter.limits.maxBufferSize } });
  const lines: unknown[] = [];
  const info = adapter.info; lines.push({ card: `${info?.vendor} ${info?.architecture} ${info?.description}` });
  let lost = ""; void gpu.lost.then((l) => { lost = `видеокарта отключилась (${l.reason}): ${l.message}`; });
  const caps = adapter.limits; lines.push({ limits: { invocations: caps.maxComputeInvocationsPerWorkgroup, side: caps.maxComputeWorkgroupSizeX, shelves: caps.maxStorageBuffersPerShaderStage, binding: caps.maxStorageBufferBindingSize } });
  const step = <T>(name: string, make: () => T | Promise<T>): Promise<T> => named(gpu, name, make).then((x) => { if (lost) throw new Trouble(`${name}: ${lost}`); return x; }, (e: unknown) => { throw lost ? new Trouble(`${name}: ${lost}; ${String(e)}`) : e; });
  for (const { name, kind, steps } of kinds) {
    core.open(kind, 10);
    const counted = [0, 1, 2, 3, 4].map((k) => core.count(k)), given = [0, 1, 2, 3, 4, 5].map((k) => { const n = core.hand(k); return new Float32Array(core.memory.buffer, core.data(), n).slice(); });
    core.run(20); core.open(kind, 10);  // прогрев
    const t = performance.now(); core.run(steps); const cpu = performance.now() - t;
    lines.push({ name, blocks: counted[0], seams: counted[1], skins: counted[2], steps, cpuMs: +cpu.toFixed(2), cpuSpeed: [core.speed(0), core.speed(1)].map((x) => +x.toFixed(3)), cpuFlowed: +core.flowed().toFixed(5) });
    for (const size of sizes) {
      const head = Object.entries({ BLOCKS: counted[0], SEAMS: counted[1], SKINS: counted[2], PATCHES: counted[3], PLANES: counted[4], SIZE: size, STEPS: chunk }).map(([k, v]) => `const ${k} = ${v}u;`).join(" ") + "\n";
      const label = `группа ${size}`, module = await step(`текст программы, ${label}`, () => gpu.createShaderModule({ code: head + code })), told = await module.getCompilationInfo();
      for (const m of told.messages) if (m.type === "error") throw new Trouble(`blow.wgsl, строка ${m.lineNum - 1}: ${m.message}`);
      const pipeline = await step(`сборка программы, ${label}`, () => gpu.createComputePipelineAsync({ layout: "auto", compute: { module, entryPoint: "main" } }));
      for (const pairs of counts) {
        const many = (one: Float32Array): GPUBuffer => { const b = gpu.createBuffer({ size: one.byteLength * pairs, usage: GPUBufferUsage.STORAGE | GPUBufferUsage.COPY_SRC, mappedAtCreation: true }), all = new Uint8Array(b.getMappedRange()), bytes = new Uint8Array(one.buffer); for (let k = 0; k < pairs; k++) all.set(bytes, k * bytes.length); b.unmap(); return b; };
        const empty = (bytes: number): GPUBuffer => gpu.createBuffer({ size: bytes * pairs, usage: GPUBufferUsage.STORAGE });
        const live = many(given[1]!), tie = gpu.createBuffer({ size: Math.ceil(given[5]!.byteLength / 16) * 16, usage: GPUBufferUsage.UNIFORM, mappedAtCreation: true });
        new Float32Array(tie.getMappedRange()).set(given[5]!); tie.unmap();
        const all = [many(given[0]!), live, many(given[2]!), empty(counted[1]! * 240), many(given[3]!), many(given[4]!), empty(counted[2]! * 48), empty((counted[0]! * 12 + 1 + counted[3]! * 3) * 4), tie];
        const group = await step(`полки, ${label}, пар ${pairs}`, () => gpu.createBindGroup({ layout: pipeline.getBindGroupLayout(0), entries: all.map((buffer, binding) => ({ binding, resource: { buffer } })) }));
        const go = async (n: number): Promise<number> => {
          const from = performance.now();
          const encoder = gpu.createCommandEncoder(); for (let k = 0; k < n; k++) { const pass = encoder.beginComputePass(); pass.setPipeline(pipeline); pass.setBindGroup(0, group); pass.dispatchWorkgroups(pairs); pass.end(); }
          gpu.queue.submit([encoder.finish()]); await gpu.queue.onSubmittedWorkDone(); return performance.now() - from;
        };
        const each: number[] = []; let left = Math.round(steps / chunk);
        while (left > 0) { const n = Math.min(2, left); each.push(await step(`счёт, ${label}, пар ${pairs}, шаги с ${steps - left * chunk}`, () => go(n))); left -= n; }
        const read = gpu.createBuffer({ size: live.size, usage: GPUBufferUsage.MAP_READ | GPUBufferUsage.COPY_DST }), encoder = gpu.createCommandEncoder();
        encoder.copyBufferToBuffer(live, 0, read, 0, live.size); await step(`чтение ответа, ${label}, пар ${pairs}`, () => { gpu.queue.submit([encoder.finish()]); return read.mapAsync(GPUMapMode.READ); });
        const state = new Float32Array(read.getMappedRange()), still = given[0]!, one = given[1]!.length, stride = one / counted[0]!, wide = still.length / counted[0]!;
        const speed = (pair: number, e: number): number => { let m = 0, v = 0; const body = new Int32Array(still.buffer); for (let k = 0; k < counted[0]!; k++) if (body[k * wide + 19] === e) { m += still[k * wide + 3]!; v += still[k * wide + 3]! * state[pair * one + k * stride + 4]!; } return v / m; };
        const flowed = (pair: number): number => { let s = 0; for (let k = 0; k < counted[0]!; k++) s += still[k * wide + 3]! * state[pair * one + k * stride + 3]!; return s; };
        lines.push({ name, size, bodies: pairs * 2, gpuMs: +each.reduce((a, b) => a + b, 0).toFixed(1), cpuAll: +(cpu * pairs).toFixed(0), speed: [speed(0, 0), speed(pairs - 1, 1)].map((x) => +x.toFixed(3)), flowed: +flowed(pairs - 1).toFixed(5) });
        for (const b of [...all, read]) b.destroy();
      }
    }
  }
  return lines;
}
/** Для проверки без человека: по одной ступени, чтобы увидеть первую, на которой сломалось. */
async function report(): Promise<string> {
  const out: string[] = [navigator.userAgent];
  for (const [steps, chunk, pairs] of [[1, 1, 1], [25, 25, 1], [300, 25, 1], [300, 25, 10], [300, 25, 100]] as const) for (const size of [64, 128, 256])
    try { out.push(JSON.stringify((await bench([{ name: "железо", kind: 0, steps }], [pairs], [size], chunk) as unknown[]).slice(steps === 1 && size === 64 ? 0 : -1))); } catch (e) { out.push(`СБОЙ шагов ${steps}, пар ${pairs}: ${e instanceof Error ? e.message : String(e)}`); if (steps === 1 && size === 256) return out.join("\n"); }
  return out.join("\n");
}
Object.assign(globalThis, { bench, report });

// Для человека: одна кнопка, один ответ.
const button = document.getElementById("go") as HTMLButtonElement, answer = document.getElementById("answer")!;
button.onclick = async () => {
  button.disabled = true; answer.textContent = "Считаю, несколько секунд…";
  await new Promise((r) => setTimeout(r, 50));
  try {
    const lines = await bench([{ name: "железо", kind: 0, steps: 300 }], [1, 10, 100], [128, 256], 25) as { bodies?: number; size?: number; gpuMs?: number; cpuAll?: number; cpuSpeed?: number[]; speed?: number[] }[];
    const right = lines.find((l) => l.cpuSpeed)!.cpuSpeed![0]!, rows = [2, 20, 200].map((n) => lines.filter((l) => l.bodies === n).sort((a, b) => a.gpuMs! - b.gpuMs!)[0]!);
    answer.innerHTML = `<table><tr><th>Тел сразу</th><th>Процессор, мс</th><th>Видеокарта, мс</th></tr>${rows.map((l) => `<tr><td>${l.bodies}</td><td>${l.cpuAll}</td><td>${l.gpuMs} <small>(${l.size})</small></td></tr>`).join("")}</table><p>Отскок: процессор ${Math.abs(right).toFixed(3)}, видеокарта ${Math.abs(rows[2]!.speed![0]!).toFixed(3)} м/с</p>`;
  } catch (e) { answer.textContent = "Не вышло: " + (e instanceof Error ? e.message : String(e)); }
  button.disabled = false; button.textContent = "Ещё раз";
};
