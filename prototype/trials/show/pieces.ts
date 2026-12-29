// После удара: из частей и порванных границ – отдельные твёрдые куски со своей массой, скоростью и вращением.
import type { Mesh, V } from "../speed/mesh"; import type { Strike } from "../speed/strike"; import { add, cross, dot, inverted, len, mul, sub, times, type M } from "./math";
const SIDES = [[1, 2, 3], [0, 3, 2], [0, 1, 3], [0, 2, 1]];
export interface Piece { mass: number; at: V; speed: V; spin: V; /** Обратный момент инерции в осях мира в миг рождения. */ ease: M; /** Треугольники снаружи, места от середины масс. */ skin: V[]; /** Точки касания: середины наружных частей, и их радиусы. */ knobs: V[]; round: number[]; /** Углы наружу – ими стоит на полу. */ feet: V[] }
export function piecesOf(mesh: Mesh, density: number, left: Awaited<ReturnType<Strike["left"]>>): Piece[] {
  const { cells, rest, volume, sides, faces } = mesh, up = cells.map((_, i) => i), root = (i: number) => { while (up[i] !== i) i = up[i] = up[up[i]!]!; return i; }; sides.forEach((s, i) => { if (!left.torn[i]) up[root(s.one)] = root(s.two); });
  const sets = new Map<number, number[]>(); cells.forEach((_, e) => { const r = root(e), l = sets.get(r); if (l) l.push(e); else sets.set(r, [e]); });
  const near = mesh.cells.map(() => Infinity), middle = cells.map(c => times(c.reduce((s, p) => add(s, rest[p]!), [0, 0, 0] as V), 0.25)); for (const s of sides) { const d = len(sub(middle[s.one]!, middle[s.two]!)); near[s.one] = Math.min(near[s.one]!, d); near[s.two] = Math.min(near[s.two]!, d); }
  return [...sets.values()].map(set => {
    let mass = 0, at: V = [0, 0, 0], push: V = [0, 0, 0], home: V = [0, 0, 0]; const alone = set.length === 1, corners = set.map(e => cells[e]!.map((p, k) => { const s = left.slot[e]![k]! * 4, u: V = [left.shift[s]!, left.shift[s + 1]!, left.shift[s + 2]!], v: V = [left.speed[s]!, left.speed[s + 1]!, left.speed[s + 2]!], m = density * volume[e]! / 4, x = add(rest[p]!, u); mass += m; at = add(at, times(x, m)); home = add(home, times(rest[p]!, m)); push = add(push, times(v, m)); return { x, v, m, p }; }));
    at = times(at, 1 / mass); home = times(home, 1 / mass); const speed = times(push, 1 / mass);
    if (alone) for (const c of corners[0]!) c.x = add(at, sub(rest[c.p]!, home)); // зерно – жёсткое: у него форма покоя
    let turn: V = [0, 0, 0]; const heavy: M = [0, 0, 0, 0, 0, 0, 0, 0, 0]; for (const c of corners.flat()) { const r = sub(c.x, at); turn = add(turn, times(cross(r, sub(c.v, speed)), c.m)); const q = dot(r, r); for (let i = 0; i < 3; i++) for (let j = 0; j < 3; j++) heavy[i * 3 + j]! += c.m * ((i === j ? q : 0) - r[i]! * r[j]!); }
    const ease = inverted(heavy), skin: V[] = [], knobs: V[] = [], round: number[] = [], feet = new Map<string, V>();
    set.forEach((e, i) => { let out = false; SIDES.forEach((f, k) => { const b = faces[e]![k]!; if (b && !left.torn[Math.abs(b) - 1]) return; out = true; for (const q of f) { const c = corners[i]![q]!, r = sub(c.x, at); skin.push(r); feet.set(`${c.p}`, r); } }); if (out) { knobs.push(sub(times(corners[i]!.reduce((s, c) => add(s, c.x), [0, 0, 0] as V), 0.25), at)); round.push(near[e]! / 2); } });
    return { mass, at, speed, spin: mul(ease, turn), ease, skin, knobs, round, feet: [...feet.values()] };
  });
}
