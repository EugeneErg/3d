// Общий вид мира для всех шагов: размеры и что где лежит.
struct World {
  cells: vec3u, count: u32,
  gravity: vec3f, dt: f32,
  size: f32, rest: f32, mesh: f32, handRadius: f32,
  hand: vec4f, handSpeed: vec4f,
  density: f32, outside: f32, spare: vec2f, // жидкость, кг/м³; сколько газа в клетке снаружи
  pulls: array<vec4f, 4>,                    // место и сила каждого притягивающего тела
  // Паспорт вещества.
  melts: f32, boils: f32, fusion: f32, vaporization: f32,
  heatSolid: f32, heatLiquid: f32, heatGas: f32, conducts: f32,
  molar: f32, swells: f32, outsideWarmth: f32, outsideVapour: f32, // последнее – доля его пара в окружении
  tension: f32, wets: f32, time: f32, sites: u32,
  chill: f32, spares: u32, gap: f32, blank: f32, // температура холодных стенок (0 – стенки не проводят тепло); запасных частиц; щель под крышкой
}
const AIR = 0f; const LIQUID = 1f; const SOLID = 2f; const OUTSIDE = 3f;
@group(0) @binding(0) var<uniform> world: World;

// Узлов на один больше, чем клеток: грани клетки лежат в узлах i и i+1.
fn node(c: vec3u) -> u32 { let m = world.cells + 1u; return c.x + m.x * (c.y + m.y * c.z); }
fn stride() -> vec3u { let m = world.cells + 1u; return vec3u(1u, m.x, m.x * m.y); }
fn gassy(kind: f32) -> bool { return kind == AIR || kind == OUTSIDE; }
fn cellOf(x: vec3f) -> vec3u { return vec3u(clamp(x / world.size, vec3f(0), vec3f(world.cells) - 0.001)); }

// Место точки между узлами. axis 0..2 – сетка этой составляющей скорости, 3 – центры клеток.
struct Spot { base: vec3u, part: vec3f }
fn spot(x: vec3f, axis: u32) -> Spot {
  let g = x / world.size;
  let n = vec3f(world.cells);
  var a = clamp(g - 0.5, vec3f(0), n - 1.0001);
  if (axis < 3u) { a[axis] = clamp(g[axis], 0f, n[axis] - 0.0001); }
  let b = vec3u(a);
  return Spot(b, a - vec3f(b));
}
fn corner(k: u32) -> vec3u { return vec3u(k & 1u, (k >> 1u) & 1u, k >> 2u); }
fn share(o: vec3u, f: vec3f) -> f32 { let w = mix(1 - f, f, vec3f(o)); return w.x * w.y * w.z; }
