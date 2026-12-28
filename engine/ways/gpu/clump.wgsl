// Куски: связные клетки, где есть частицы, держащие форму. Номер куска – номер его наименьшей клетки плюс один.
// Ячейки корня сначала суммы (целые), потом движение куска (дробные): COM, SPEED, SPIN; HIT – насколько он зашёл в стенку, по шести сторонам.
@group(0) @binding(2) var<storage, read_write> motion: array<vec4f>;
@group(0) @binding(3) var<storage, read_write> clump: array<atomic<i32>>;
@group(0) @binding(4) var<storage, read_write> seen: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> mixes: array<Mix>;
const WIDTH = 24u; const NAME = 0u; const COUNT = 1u; const MASS = 2u; const PLACE = 3u; const PUSH = 6u; const TURN = 9u; const SPREAD = 12u; const STUCK = 18u;
const FIRM = 19u; // после bulk: кусок никому не поддаётся – прирос или его держат
const COM = 2u; const SPEED = 5u; const SPIN = 8u; const HIT = 12u;
// Дробность целых сумм: у каждой свой размах.
const MASSES = 256f; const SPEEDS = 16384f; const TURNS = 256f; const SPREADS = 16f; const HITS = 65536f;
// Сколько стенок у клетки.
fn walls(c: vec3u) -> i32 {
  var n = 0; let i = node(c);
  for (var a = 0u; a < 3u; a++) { n += i32(c[a] > 0u && room[i - stride()[a]].x == 1) + i32(room[i + stride()[a]].x == 1); }
  return n;
}
fn slot(i: u32, k: u32) -> u32 { return i * WIDTH + k; }
fn number(i: u32) -> i32 { return atomicLoad(&clump[slot(i, NAME)]); }
fn top(start: i32) -> i32 { var v = start; for (var k = 0; k < 4096 && v > 0; k++) { let n = number(u32(v - 1)); if (n == v) { break; } v = n; } return v; }
fn vector(r: u32, k: u32) -> vec3f { return vec3f(bitcast<f32>(atomicLoad(&clump[slot(r, k)])), bitcast<f32>(atomicLoad(&clump[slot(r, k + 1u)])), bitcast<f32>(atomicLoad(&clump[slot(r, k + 2u)]))); }
fn store3(r: u32, k: u32, v: vec3f) { for (var a = 0u; a < 3u; a++) { atomicStore(&clump[slot(r, k + a)], bitcast<i32>(v[a])); } }
fn even_(v: f32, seed: u32) -> i32 { return i32(floor(v + f32(((bitcast<u32>(v) ^ (seed * 40503u)) * 2654435761u) >> 16u) / 65536f)); }
// Место от начала куска, в клетках: у большого куска числа остаются малыми.
fn origin(r: u32) -> vec3f { let m = world.cells + 1u; return vec3f(f32(r % m.x), f32((r / m.x) % m.y), f32(r / (m.x * m.y))); }
// Кусок, которому принадлежит частица; пусто – она течёт.
fn piece(p: u32) -> i32 {
  if (p >= world.count || place[p].y < -500) { return 0; }
  var m = mixes[p]; if (!stands(&m)) { return 0; }
  return number(node(cellOf(place[p].xyz)));
}
fn turned(v: vec3f, w: vec3f) -> vec3f { let a = length(w); if (a < 1e-7) { return v + cross(w, v); } let n = w / a; return v * cos(a) + cross(n, v) * sin(a) + n * dot(n, v) * (1 - cos(a)); }
