// Видеокарта и всё, чем одна отличается от другой. Закон один на всех; под карту подбираем только способ запуска, размер группы потоков и сколько шагов считать за раз.
export class Trouble extends Error {}
/** Safari кладёт в ошибку весь текст программы; суть – в строке со словом error. */
const gist = (whole: string): string => { const at = whole.search(/program_source:\d+:\d+: error/); return (at < 0 ? whole : whole.slice(at)).slice(0, 700); };
const words = (e: unknown): string => gist(e instanceof Error ? e.message : String(e));

export class Card {
  lost = "";
  private constructor(readonly gpu: GPUDevice, readonly adapter: GPUAdapter) {
    void gpu.lost.then((l) => { this.lost = `видеокарта отключилась (${l.reason || "без причины"}): ${l.message || "без пояснения"}`; });
  }
  static async open(): Promise<Card> {
    if (!navigator.gpu) throw new Trouble("В этом браузере нет WebGPU");
    const adapter = await navigator.gpu.requestAdapter({ powerPreference: "high-performance" });
    if (!adapter) throw new Trouble("WebGPU есть, но видеокарту браузер не дал");
    const { maxStorageBufferBindingSize, maxBufferSize } = adapter.limits;
    return new Card(await adapter.requestDevice({ requiredLimits: { maxStorageBufferBindingSize, maxBufferSize } }), adapter);
  }
  get name(): string { const i = this.adapter.info, l = this.adapter.limits; return `${[i?.vendor, i?.architecture, i?.description].filter(Boolean).join(" ") || "без имени"}; потоков в группе до ${l.maxComputeInvocationsPerWorkgroup}, буферов ${l.maxStorageBuffersPerShaderStage}, память группы ${l.maxComputeWorkgroupStorageSize} Б`; }
  allows(size: number): boolean { return size <= Math.min(this.gpu.limits.maxComputeInvocationsPerWorkgroup, this.gpu.limits.maxComputeWorkgroupSizeX); }

  /** Ошибку видеокарта отдаёт позже и без имени, поэтому у каждого шага имя и своя ловушка. */
  async step<T>(name: string, make: () => T | Promise<T>): Promise<T> {
    const kinds = ["validation", "out-of-memory", "internal"] as const;
    for (const k of kinds) this.gpu.pushErrorScope(k);
    let made: T | undefined, first = "";
    try { made = await make(); } catch (e) { first = words(e); }
    for (const k of [...kinds].reverse()) { const e = await this.gpu.popErrorScope().catch(() => null); if (e) first = `${k}: ${gist(e.message)}`; }
    await new Promise((r) => setTimeout(r, 0));  // потеря карты приходит отдельно
    if (this.lost || first) throw new Trouble(`${name} – ${[this.lost, first].filter(Boolean).join("; ")}`);
    return made as T;
  }
  /** Программы из одного текста, по одной на каждую точку входа; полки у них общие: только чтение, чтение с записью или постоянные. */
  async programs(name: string, code: string, entries: string[], shelves: GPUBufferBindingType[]): Promise<{ layout: GPUBindGroupLayout; made: GPUComputePipeline[] }> {
    const module = await this.step(`${name}: текст`, () => this.gpu.createShaderModule({ code }));
    for (const m of (await module.getCompilationInfo()).messages) if (m.type === "error") throw new Trouble(`${name}, строка ${m.lineNum}: ${m.message} «${code.split("\n")[m.lineNum - 1]?.trim().slice(0, 160)}»`);
    const layout = this.gpu.createBindGroupLayout({ entries: shelves.map((type, binding) => ({ binding, visibility: GPUShaderStage.COMPUTE, buffer: { type } })) }), made: GPUComputePipeline[] = [];
    for (const entryPoint of entries) made.push(await this.step(`${name}: сборка ${entryPoint}`, () => this.gpu.createComputePipelineAsync({ layout: this.gpu.createPipelineLayout({ bindGroupLayouts: [layout] }), compute: { module, entryPoint } })));
    return { layout, made };
  }
  close(): void { this.gpu.destroy(); }
}
