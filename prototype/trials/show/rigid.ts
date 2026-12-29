// Куски после удара: летят, падают, толкаются (Müller и другие, 2020, по памяти). Черновик: касание – шарик внутри каждой наружной части, поэтому куски могут чуть заходить друг в друга.
import type { Piece } from "./pieces"; import { add, back, cross, dot, len, mul, spun, sub, times, turned, type M, type Q, type V } from "./math";
const G = 9.81, PIECES = 16; // мелких шагов в кадре
export class Lump { turn: Q = [0, 0, 0, 1]; was: V; old: Q = this.turn; constructor(readonly id: number, readonly mass: number, public at: V, public speed: V, public spin: V, readonly ease: M, readonly knobs: V[], readonly round: number[], readonly feet: V[]) { this.was = at; this.reach = Math.max(...round, ...feet.map(len)); }
  eased(v: V): V { return spun(this.turn, mul(this.ease, back(this.turn, v))); } place(r: V): V { return add(this.at, spun(this.turn, r)); }
  /** Сдвинуть точку r (от середины, в осях мира) на толчок p. */
  push(r: V, p: V): void { this.at = add(this.at, times(p, 1 / this.mass)); this.turn = turned(this.turn, this.eased(cross(r, p))); }
  gives(r: V, n: V): number { const c = cross(r, n); return 1 / this.mass + dot(c, this.eased(c)); }
  reach = 0; still = 0; get asleep(): boolean { return this.still > 0.5; }
  before(r: V): V { return add(this.was, spun(this.old, back(this.turn, r))); } }
interface Meeting { a: Lump; b: Lump; i: number; j: number }
export class Heap {
  readonly lumps: Lump[]; quiet = 0;
  constructor(pieces: Piece[], ball: { at: V; speed: V; radius: number; mass: number }, private readonly rubs: number) {
    const k = 1 / (0.4 * ball.mass * ball.radius ** 2); this.lumps = pieces.map((p, i) => new Lump(i, p.mass, p.at, p.speed, p.spin, p.ease, p.knobs, p.round, p.feet)); this.lumps.push(new Lump(pieces.length, ball.mass, ball.at, ball.speed, [0, 0, 0], [k, 0, 0, 0, k, 0, 0, 0, k], [[0, 0, 0]], [ball.radius], []));
  }
  get ball(): Lump { return this.lumps[this.lumps.length - 1]!; }
  step(dt: number): void {
    const h = dt / PIECES, near = this.meetings(dt), live = this.lumps.filter(l => !l.asleep); let most = 0; // улёгшееся не считаем, пока его не тронут
    for (let s = 0; s < PIECES; s++) {
      for (const l of this.lumps) { l.was = l.at; l.old = l.turn; }
      for (const l of live) { l.speed = add(l.speed, [0, -G * h, 0]); l.at = add(l.at, times(l.speed, h)); l.turn = turned(l.turn, times(l.spin, h)); }
      for (const m of near) this.apart(m); for (const l of live) this.floor(l);
      for (const l of live) { l.speed = times(sub(l.at, l.was), 1 / h); const [x, y, z, w] = l.old, [a, b, c, d] = l.turn, q = d * w + a * x + b * y + c * z, k = (q < 0 ? -2 : 2) / h; l.spin = [(a * w - d * x - b * z + c * y) * k, (b * w - d * y - c * x + a * z) * k, (c * w - d * z - a * y + b * x) * k]; most = Math.max(most, len(l.speed)); }
      for (const l of this.lumps) if (l.asleep) { l.at = l.was; l.turn = l.old; l.speed = l.spin = [0, 0, 0]; }
    }
    for (const l of live) l.still = len(l.speed) + len(l.spin) * l.reach < 0.04 ? l.still + dt : 0;
    this.quiet = most < 0.05 ? this.quiet + dt : 0;
  }
  private solve(a: Lump, b: Lump | null, ra: V, rb: V, n: V, deep: number): void { // n толкает a
    const w = a.gives(ra, n) + (b ? b.gives(rb, n) : 0), j = deep / w; a.push(ra, times(n, j)); b?.push(rb, times(n, -j));
    let slip = sub(add(a.at, ra), a.before(ra)); if (b) slip = sub(slip, sub(add(b.at, rb), b.before(rb))); slip = sub(slip, times(n, dot(slip, n))); const l = len(slip); if (l < 1e-9) return; // трение: сдвиг за шаг гасится, пока хватает прижима
    const t = times(slip, 1 / l), k = Math.min(l / (a.gives(ra, t) + (b ? b.gives(rb, t) : 0)), this.rubs * j); a.push(ra, times(t, -k)); b?.push(rb, times(t, k));
  }
  private apart({ a, b, i, j }: Meeting): void { const ra = spun(a.turn, a.knobs[i]!), rb = spun(b.turn, b.knobs[j]!), d = sub(add(a.at, ra), add(b.at, rb)), l = len(d), deep = a.round[i]! + b.round[j]! - l; if (deep <= 0 || l === 0) return; const n = times(d, 1 / l); this.solve(a, b, sub(ra, times(n, a.round[i]!)), add(rb, times(n, b.round[j]!)), n, deep); }
  private floor(l: Lump): void { if (l.at[1] > l.reach) return; if (!l.feet.length) { const deep = l.round[0]! - l.at[1]; if (deep > 0) this.solve(l, null, [0, -l.round[0]!, 0], [0, 0, 0], [0, 1, 0], deep); return; } for (const f of l.feet) { const r = spun(l.turn, f), y = l.at[1] + r[1]; if (y < 0) this.solve(l, null, r, [0, 0, 0], [0, 1, 0], -y); } }
  private meet(found: Meeting[], a: Lump, b: Lump, i: number, j: number): void { if (a.asleep && b.asleep) return; if (a.asleep && len(b.speed) > 0.3) a.still = 0; if (b.asleep && len(a.speed) > 0.3) b.still = 0; found.push({ a, b, i, j }); }
  /** Кто за кадр может встретиться: шарики раскладываем по клеткам. */
  private meetings(dt: number): Meeting[] {
    const { lumps } = this, ball = this.ball, all: { l: Lump; i: number; p: V }[] = []; let wide = 0; for (const l of lumps) if (l !== ball) l.knobs.forEach((k, i) => { all.push({ l, i, p: l.place(k) }); wide = Math.max(wide, l.round[i]!); });
    const size = wide * 2 + 0.01, cells = new Map<number, typeof all>(), key = (x: number, y: number, z: number) => (x + 512) * 1048576 + (y + 512) * 1024 + z + 512, found: Meeting[] = [], c = (v: number) => Math.max(-510, Math.min(510, Math.floor(v / size)));
    for (const q of all) { const k = key(c(q.p[0]), c(q.p[1]), c(q.p[2])), l = cells.get(k); if (l) l.push(q); else cells.set(k, [q]); }
    for (const q of all) { for (let x = -1; x < 2; x++) for (let y = -1; y < 2; y++) for (let z = -1; z < 2; z++) for (const o of cells.get(key(c(q.p[0]) + x, c(q.p[1]) + y, c(q.p[2]) + z)) ?? []) if (o.l !== q.l && (o.l.mass > q.l.mass || (o.l.mass === q.l.mass && o.l.id > q.l.id))) { const reach = q.l.round[q.i]! + o.l.round[o.i]! + len(sub(q.l.speed, o.l.speed)) * dt; if (len(sub(q.p, o.p)) < reach) this.meet(found, q.l, o.l, q.i, o.i); }
      if (len(sub(q.p, ball.at)) < ball.round[0]! + q.l.round[q.i]! + len(sub(q.l.speed, ball.speed)) * dt) this.meet(found, q.l, ball, q.i, 0); }
    return found;
  }
}
