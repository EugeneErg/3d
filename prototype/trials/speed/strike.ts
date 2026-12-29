// Удар шара по бруску целиком на видеокарте: (объёмы → их средние →) границы → части → узлы → шар, и так тысячи раз.
import head from "./head.wgsl"; import border from "./border.wgsl"; import part from "./part.wgsl"; import node from "./node.wgsl"; import ball from "./ball.wgsl"; import swell from "./swell.wgsl"; import even from "./even.wgsl";
import type { Mesh } from "./mesh";
export interface Matter { young: number; poisson: number; density: number; yields: number; hardens: number; power: number; draws: number; tears: number; cracks: number; spread: number; rubs: number }
export class Strike {
  readonly dt: number; /** Где в памяти лежит каждый угол каждой части. */ private readonly slot: number[][]; private readonly crew: { pipe: GPUComputePipeline; group: GPUBindGroup; many: number }[]; private readonly store: Record<string, GPUBuffer> = {};
  constructor(private readonly gpu: GPUDevice, readonly mesh: Mesh, m: Matter, from: [number, number, number], speed: number, dice: () => number) {
    const shear = m.young / 2 / (1 + m.poisson), bulk = m.young / 3 / (1 - 2 * m.poisson), sound = Math.sqrt((bulk + 4 * shear / 3) / m.density), Q = mesh.cells.length; this.dt = 0.35 * mesh.thin / sound;
    const make = (name: string, data: ArrayBuffer, usage = GPUBufferUsage.STORAGE) => { const b = this.store[name] = gpu.createBuffer({ size: Math.max(16, data.byteLength), usage: usage | GPUBufferUsage.COPY_DST | GPUBufferUsage.COPY_SRC }); gpu.queue.writeBuffer(b, 0, data); return b; }, sheet = (n: number) => { const b = new ArrayBuffer(n * 4); return { b, f: new Float32Array(b), u: new Uint32Array(b), i: new Int32Array(b) }; };
    make("world", new Float32Array([this.dt, m.young, shear, bulk, m.tears, m.cracks, m.rubs, m.tears / m.density / sound, m.yields, m.hardens, m.power, m.draws, 0.1, 33, 4 / m.density, 0]).buffer, GPUBufferUsage.UNIFORM);
    const first: number[] = []; let all = 0; for (const c of mesh.corners) { first.push(all); all += c.length; } const slot = this.slot = mesh.cells.map(() => [0, 0, 0, 0]); mesh.corners.forEach((c, p) => c.forEach(([e, k], j) => slot[e]![k] = first[p]! + j));
    const parts = sheet(Q * 12), slots = sheet(Q * 4), faces = sheet(Q * 4), shift = sheet(all * 4), swift = sheet(all * 4), nodes = sheet(mesh.rest.length * 8), sides = sheet(mesh.sides.length * 20), ring: number[][] = mesh.rest.map(() => []);
    for (let e = 0; e < Q; e++) { mesh.inverse[e]!.forEach((g, k) => parts.f.set(g, e * 12 + k * 4)); parts.f[e * 12 + 3] = mesh.volume[e]!; slots.u.set(slot[e]!, e * 4); faces.i.set(mesh.faces[e]!, e * 4); for (const s of slot[e]!) swift.f[s * 4 + 3] = m.density * mesh.volume[e]! / 4; }
    mesh.rest.forEach((p, k) => { nodes.f.set(p, k * 8); nodes.u[k * 8 + 3] = first[k]!; nodes.u[k * 8 + 4] = mesh.corners[k]!.length; });
    mesh.sides.forEach((s, i) => {
      const o = i * 20, pack = (l: number[]) => l[0]! | l[1]! << 2 | l[2]! << 4, own = (mesh.volume[s.one]! + mesh.volume[s.two]!) / 4; sides.u.set([s.one, s.two, pack(s.a), pack(s.b), ...s.nodes], o);
      sides.f[o + 7] = m.tears * (1e-4 / own) ** (1 / m.spread) * (-Math.log(Math.max(dice(), 1e-12))) ** (1 / m.spread); sides.f.set(s.along, o + 8); sides.f[o + 11] = s.area; sides.f.set(s.across, o + 12); sides.f[o + 15] = Math.sqrt(s.area); sides.f.set(s.out, o + 16);
      s.nodes.forEach((p, k) => ring[p]!.push((i << 10 | (slot[s.two]![s.b[k]!]! - first[p]!) << 5 | (slot[s.one]![s.a[k]!]! - first[p]!)) >>> 0));
    });
    const long = ring.reduce((s, r) => s + r.length, 0), web = sheet(mesh.rest.length * 2 + long * 2 + all); let w = mesh.rest.length * 2; ring.forEach((r, p) => { web.u.set([w, r.length], p * 2); for (const q of r) { web.u[w] = q; w += 2; } }); // пока всё цело, у всех углов узла группа ноль
    make("parts", parts.b); make("slots", slots.b); make("faces", faces.b); make("shift", shift.b); make("speed", swift.b); make("nodes", nodes.b); make("borders", sides.b); make("web", web.b);
    make("plastic", new ArrayBuffer(Q * 32)); make("stress", new ArrayBuffer(Q * 32)); make("force", new ArrayBuffer(all * 16)); make("crack", new ArrayBuffer(mesh.sides.length * 48)); make("dirty", new ArrayBuffer(mesh.rest.length * 4));
    make("ball", new Float32Array([...from, 0, 0, 0, speed, 0, 0, 0, 0, 0]).buffer);
    const crew = (code: string, names: Record<number, string>, many: number) => { const pipe = gpu.createComputePipeline({ layout: "auto", compute: { module: gpu.createShaderModule({ code: head + code }), entryPoint: "main" } }); return { pipe, many, group: gpu.createBindGroup({ layout: pipe.getBindGroupLayout(0), entries: Object.entries(names).map(([binding, n]) => ({ binding: Number(binding), resource: { buffer: this.store[n]! } })) }) }; };
    this.crew = [...(bulk > 2 * shear ? [crew(swell, { 1: "parts", 2: "slots", 3: "shift", 5: "force" }, Math.ceil(Q / 64)), crew(even, { 0: "world", 1: "nodes", 2: "web", 3: "shift", 4: "speed", 5: "force" }, Math.ceil(mesh.rest.length / 64))] : []), crew(border, { 0: "world", 1: "borders", 2: "slots", 3: "shift", 4: "speed", 5: "stress", 6: "crack", 7: "web", 8: "dirty" }, Math.ceil(mesh.sides.length / 64)), crew(part, { 0: "world", 1: "parts", 2: "slots", 3: "faces", 4: "shift", 5: "plastic", 6: "stress", 7: "crack", 8: "force" }, Math.ceil(Q / 64)),
      crew(node, { 0: "world", 1: "nodes", 2: "web", 3: "shift", 4: "speed", 5: "force", 6: "dirty", 7: "crack", 8: "ball" }, Math.ceil(mesh.rest.length / 64)), crew(ball, { 0: "world", 8: "ball" }, 1)];
  }
  run(steps: number): void { const e = this.gpu.createCommandEncoder(), p = e.beginComputePass(); for (let k = 0; k < steps; k++) for (const c of this.crew) { p.setPipeline(c.pipe); p.setBindGroup(0, c.group); p.dispatchWorkgroups(c.many); } p.end(); this.gpu.queue.submit([e.finish()]); }
  done(): Promise<undefined> { return this.gpu.queue.onSubmittedWorkDone(); }
  private async read(name: string): Promise<ArrayBuffer> { const s = this.store[name]!, b = this.gpu.createBuffer({ size: s.size, usage: GPUBufferUsage.COPY_DST | GPUBufferUsage.MAP_READ }), e = this.gpu.createCommandEncoder(); e.copyBufferToBuffer(s, 0, b, 0, s.size); this.gpu.queue.submit([e.finish()]); await b.mapAsync(GPUMapMode.READ); const r = b.getMappedRange().slice(0); b.destroy(); return r; }
  /** Чем кончилось: скорость шара, доли крупных кусков, доля мелочи, сколько ушло на трещины. */
  async outcome() {
    const ball = new Float32Array(await this.read("ball")), crack = await this.read("crack"), u = new Uint32Array(crack), { sides, volume } = this.mesh, up = volume.map((_, i) => i), root = (i: number) => { while (up[i] !== i) i = up[i] = up[up[i]!]!; return i; };
    sides.forEach((s, i) => { if (u[i * 12 + 8]! < 2) up[root(s.one)] = root(s.two); }); const sum = new Map<number, number>(); let all = 0; volume.forEach((v, i) => { all += v; sum.set(root(i), (sum.get(root(i)) ?? 0) + v); });
    const big = [...sum.values()].map(v => v / all).sort((a, b) => b - a), v = new Float32Array(await this.read("speed")); let bad = 0; for (const q of v) if (!Number.isFinite(q)) bad++;
    return { ball: ball[6]!, big: big.filter(q => q > 0.005), crumbs: big.filter(q => q <= 0.005).reduce((s, q) => s + q, 0), bad };
  }
  /** Что стало с телом: сдвиги и скорости углов частей, какие границы порвались насквозь, шар. */
  async left() {
    const [shift, speed, crack, ball] = await Promise.all(["shift", "speed", "crack", "ball"].map(n => this.read(n))) as [ArrayBuffer, ArrayBuffer, ArrayBuffer, ArrayBuffer], u = new Uint32Array(crack), b = new Float32Array(ball), s = new Float32Array(shift), v = new Float32Array(speed);
    return { slot: this.slot, shift: s, speed: v, torn: this.mesh.sides.map((_, i) => u[i * 12 + 8]! >= 2), ball: { at: [...b.slice(0, 3)], speed: [...b.slice(4, 7)] } };
  }
  free(): void { for (const b of Object.values(this.store)) b.destroy(); }
}
