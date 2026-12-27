// Пузырь – отдельный предмет: место, скорость, сколько в нём чужого газа и пара (м³ при одной атмосфере и 300 К).
// Первые world.sites – те, что сидят на своих ямках в стенке. Остальные всплывают.
struct Bubble { at: vec3f, alive: f32, v: vec3f, age: f32, own: f32, vapour: f32, r: f32, into: f32 }
struct Site { at: vec3f, need: f32, n: vec3f, watts: f32 } // need – перегрев, при котором ямка просыпается
@group(0) @binding(1) var<storage, read_write> bubbles: array<Bubble>;
@group(0) @binding(2) var<storage, read_write> tray: array<atomic<i32>>; // 0 – очередь, дальше по 8 на пузырь
@group(0) @binding(3) var<storage, read_write> pile: array<atomic<i32>>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> sites: array<Site>;
@group(0) @binding(7) var<storage, read_write> press: array<f32>;
@group(0) @binding(8) var<storage, read_write> room: array<vec4f>;
const MANY = 1536u;
const TINY = 0.0002; // мельче не ведём, м
fn chance(a: u32, b: u32) -> f32 {
  var h = a * 747796405u + b * 2891336453u; h = ((h >> ((h >> 28u) + 4u)) ^ h) * 277803737u;
  return f32((h >> 22u) ^ h) / 4294967296f;
}
fn sizeOf(b: Bubble, t: f32, p: f32) -> f32 {
  return pow(max((b.own + b.vapour) * t / ROOM * ATMOSPHERE / max(p, 100f), 0f) * 0.238732, 0.333333);
}
// Давление внутри: сколько газа набилось в нынешний размер.
fn inside(b: Bubble, t: f32) -> f32 { return (b.own + b.vapour) * t / ROOM * ATMOSPHERE / (4.18879 * b.r * b.r * b.r); }
// Размер не меняется мгновенно: воде надо раздвинуться (Рэлей, 1917).
fn resize(b: Bubble, t: f32, p: f32) -> f32 {
  let goal = sizeOf(b, t, p); let hop = sqrt(0.667 * abs(inside(b, t) - p) / world.density) * world.dt;
  // Сквозь стенки не растёт: шире половины сосуда ему некуда.
  let room = vec3f(world.cells) * world.size; let most = 0.45 * min(room.x, min(room.y, room.z));
  return clamp(goal, b.r - hop, min(b.r + hop, max(most, TINY)));
}
fn kindAt(x: vec3f) -> f32 {
  if (any(x < vec3f(0)) || any(x >= vec3f(world.cells) * world.size)) { return SOLID; }
  return before[node(cellOf(x))].w;
}
// Обмен с жидкостью вокруг: в перегретой растёт, в холодной гаснет. Тепло берётся там, где касается.
fn trade(b: Bubble, extra: f32) -> f32 {
  let s = world.size; let unit = world.density * s * s * s / world.rest; let ts = boiling(inside(b, room[node(cellOf(b.at))].w));
  let toGas = GAS * ROOM / (world.molar * ATMOSPHERE);
  let area = 12.566 * b.r * b.r; var got = 0f;
  for (var k = 0u; k < 7u; k++) {
    var x = b.at;
    if (k > 0u) { x[(k - 1u) % 3u] += select(-b.r, b.r, k > 3u); }
    if (kindAt(x) != LIQUID) { continue; }
    let i = node(cellOf(x)); let t = room[i].w; let l = latent(t);
    let m = f32(atomicLoad(&pile[i * 24u + 12u])) / 8192f * unit;
    let most = 0.1 * m * world.heatLiquid * abs(t - ts) / l;
    var dm = clamp(area / 7 * film(2 * b.r) * (t - ts) * world.dt / l, -most, most);
    if (k == 0u) { dm += extra; }
    dm = max(dm, -b.vapour / 7 / toGas);
    got += dm * toGas;
    atomicAdd(&pile[i * 24u + 17u], i32(round(dm / unit * 16777216f)));
    atomicAdd(&pile[i * 24u + 18u], i32(round(dm / unit * l / 1000 * 65536f)));
  }
  return got;
}
