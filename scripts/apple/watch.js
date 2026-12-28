// Подслушивает видеокарту: каждую программу и каждую запись команд проверяет отдельно и помнит ошибки в том порядке, в каком они случились.
globalThis.TROUBLE = []; globalThis.HEARD = new Map();
const tell = t => { const n = (HEARD.get(t) ?? 0) + 1; HEARD.set(t, n); if (n === 1) TROUBLE.push(t); };
addEventListener("error", e => tell("страница: " + e.message)); addEventListener("unhandledrejection", e => tell("страница: " + (e.reason?.message ?? e.reason)));
if (navigator.gpu) {
  const real = GPUAdapter.prototype.requestDevice;
  GPUAdapter.prototype.requestDevice = async function (...a) {
    const gpu = await real.apply(this, a), info = this.info; tell(`карта: ${info?.vendor} ${info?.architecture} ${info?.description}`);
    gpu.addEventListener("uncapturederror", e => tell("ошибка: " + e.error.message));
    const guard = (host, name, label) => { const was = host[name]; host[name] = function (...x) { gpu.pushErrorScope("validation"); const r = was.apply(this, x); gpu.popErrorScope().then(e => { if (e) tell(`${label(x, this)}: ${e.message}`); }, () => {}); return r; }; };
    const shader = gpu.createShaderModule; gpu.createShaderModule = function (d) { const m = shader.call(this, d); m.getCompilationInfo().then(i => { for (const q of i.messages) if (q.type === "error") tell(`программа ${d.label ?? d.code.slice(0, 60)}: ${q.lineNum}:${q.linePos} ${q.message} «${d.code.split("\n")[q.lineNum - 1]?.slice(0, 160)}»`); }); return m; };
    guard(gpu, "createComputePipeline", x => "сборка счёта " + x[0].label); guard(gpu, "createRenderPipeline", () => "сборка картинки"); guard(gpu, "createBindGroup", () => "полки"); guard(gpu, "createBuffer", x => "память " + x[0].size); guard(gpu, "createTexture", x => "текстура " + JSON.stringify(x[0].size));
    let last = "", names = new WeakMap(), log = []; const makePipe = gpu.createComputePipeline; gpu.createComputePipeline = function (d) { const p = makePipe.call(this, d); names.set(p, d.label || "картинка: " + JSON.stringify(d.compute.constants ?? {})); return p; };
    const P = GPUComputePassEncoder.prototype, set = P.setPipeline; P.setPipeline = function (p) { last = names.get(p); return set.call(this, p); };
    const step = (host, name) => guard(host, name, x => `${name} после «${last}» ${x.filter(q => typeof q === "number").join()}`);
    for (const n of ["dispatchWorkgroups", "dispatchWorkgroupsIndirect", "setBindGroup", "end"]) step(P, n);
    for (const n of ["beginComputePass", "beginRenderPass", "clearBuffer", "copyBufferToBuffer", "finish"]) step(GPUCommandEncoder.prototype, n);
    for (const n of ["draw", "end", "setBindGroup"]) step(GPURenderPassEncoder.prototype, n);
    guard(gpu.queue, "submit", () => "submit"); return gpu;
  };
}
