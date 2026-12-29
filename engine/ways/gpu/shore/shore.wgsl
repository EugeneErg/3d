// Берег: где вода встречает тела. Вода видит тело как набор точек, каждая отвечает за свой кусочек объёма. Точки стоят в осях тела и едут с ним,
// поэтому объём, который тело вытесняет, не зависит от того, как оно легло на сетку.
struct Point { at: vec3f, bulk: f32, who: u32 } // место в осях тела, м; сколько объёма, частиц; номер тела
struct Points { many: u32, lost: u32, room: u32, spare: u32, from_: array<u32, STARTS>, list: array<Point> } // from_ – с какой точки начинается каждое тело
const STARTS = 2048u; // тел не больше, с запасом на единицу
@group(0) @binding(1) var<storage, read_write> bodies: array<Body>;
@group(0) @binding(2) var<storage, read_write> shape: array<vec4f>;
@group(0) @binding(7) var<storage, read_write> points: Points;
// Своё в таблице кусков, на местах, которые нужны только кускам из частиц: сумма долей точек, скорость до шага.
const BULKS = 37u; const WAS = 38u;
fn swims(b: Body) -> bool { return b.alive != 0 && b.light > 0; }
// Ящик вокруг тела в его осях и на сколько частей его делят точки: не крупнее шага частиц, полклетки.
struct Crate { low: vec3f, high: vec3f, parts: vec3u }
fn crateOf(b: Body) -> Crate {
  var c = Crate(vec3f(0), vec3f(0), vec3u(1)); if (b.planes.y > 0) { c.low = vec3f(1e9); c.high = vec3f(-1e9); for (var k = 0u; k < b.corners.y; k++) { let v = shape[b.corners.x + k].xyz; c.low = min(c.low, v); c.high = max(c.high, v); } }
  c.low -= b.round; c.high += b.round; c.parts = vec3u(max(ceil((c.high - c.low) / (0.5 * world.size) - 1e-3), vec3f(1))); return c;
}
fn spaceOf(b: Body) -> f32 { return 1 / (b.light * world.kind[u32(b.kind)].packs); }
fn grainBulk() -> f32 { return world.size * world.size * world.size / world.rest; } // объём частицы, м³
// Тело, каким его видит вода в этом шаге: на полпути до следующего места. Сила в середине пути, а не в начале, – и качка на воде сама собой не нарастает и не гаснет (шаг Верле, 1967).
fn halfway(i: u32) -> Body { var b = bodies[i]; let t = world.dt / 2; b.at += b.speed * t; let h = b.spin * t / 2; b.turn = normalize(b.turn + vec4f(h * b.turn.w + cross(h, b.turn.xyz), -dot(h, b.turn.xyz))); return b; }
// Точка p в мире. Доли точек приведены к точному объёму тела.
struct Mark { x: vec3f, bulk: f32, r: u32, inside: bool }
fn markOf(p: u32) -> Mark {
  let q = points.list[p]; let b = halfway(q.who); let x = b.at + turned(b.turn, q.at); let top = vec3f(world.cells) * world.size;
  return Mark(x, q.bulk * spaceOf(b) / grainBulk() * STAMP / f32(max(atomicLoad(&clump[body(q.who, BULKS)]), 1)), q.who, all(x > vec3f(0)) && all(x < top));
}
