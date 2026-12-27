// Пузырь – отдельный предмет: место, скорость, размер и смесь, как у всех.
// Первые world.sites – те, что сидят на своих ямках в стенке. Остальные всплывают.
struct Bubble { at: vec3f, alive: f32, v: vec3f, age: f32, r: f32, into: f32, warm: f32, amount: f32, gas: Mix }
struct Site { at: vec3f, need: f32, n: vec3f, spare: f32 } // need – перегрев, при котором ямка просыпается
@group(0) @binding(1) var<storage, read_write> bubbles: array<Bubble>;
@group(0) @binding(2) var<storage, read_write> tray: array<atomic<i32>>; // 0 – очередь, дальше по 16 на пузырь
@group(0) @binding(3) var<storage, read_write> book: array<atomic<i32>>;
@group(0) @binding(4) var<storage, read_write> seen: array<vec4f>;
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
// Температура и количество газа – из смеси: м³ при одной атмосфере, с учётом тепла.
fn gauge(b: ptr<function, Bubble>) {
  var m = (*b).gas; (*b).warm = gasWarmth(&m); (*b).amount = molesOf(&m) * MOLAR_GAS * (*b).warm / ATMOSPHERE;
}
fn sizeOf(b: Bubble, p: f32) -> f32 { return pow(max(b.amount * ATMOSPHERE / max(p, 100f), 0f) * 0.238732, 0.333333); }
// Давление внутри: сколько газа набилось в нынешний размер.
fn inside(b: Bubble) -> f32 { return b.amount * ATMOSPHERE / (4.18879 * b.r * b.r * b.r); }
// Размер не меняется мгновенно: воде надо раздвинуться (Рэлей, 1917).
fn resize(b: Bubble, p: f32) -> f32 {
  let goal = sizeOf(b, p); let hop = sqrt(0.667 * abs(inside(b) - p) / world.density) * world.dt;
  // Сквозь стенки не растёт: шире половины сосуда ему некуда.
  let room = vec3f(world.cells) * world.size; let most = 0.45 * min(room.x, min(room.y, room.z));
  return clamp(goal, b.r - hop, min(b.r + hop, max(most, TINY)));
}
fn kindAt(x: vec3f) -> f32 {
  if (any(x < vec3f(0)) || any(x >= vec3f(world.cells) * world.size)) { return SOLID; }
  return before[node(cellOf(x))].w;
}
// В стенку пузырь не лезет: упирается в грань её клетки.
fn keepOut(x: vec3f, r: f32) -> vec3f {
  var q = x;
  for (var k = 0u; k < 6u; k++) {
    let a = k % 3u; let s = select(-1f, 1f, k > 2u); var y = q; y[a] += s * r;
    if (kindAt(q) == SOLID || kindAt(y) != SOLID) { continue; }
    let face = floor(y[a] / world.size) + select(1f, 0f, s > 0);
    if (r < 0.9 * world.size) { q[a] = face * world.size - s * (r + 0.00001); }
  }
  return q;
}
// Обмен с жидкостью вокруг: в перегретой растёт, в холодной гаснет. Тепло берётся там, где касается.
// extra – сколько пара, кг, подвела стенка под ямкой.
fn trade(b: ptr<function, Bubble>, extra: f32) {
  let ts = boiling(MAIN, max(inside(*b), 100f)); let l = latent(MAIN, ts);
  let area = 12.566 * (*b).r * (*b).r;
  for (var k = 0u; k < 7u; k++) {
    var x = (*b).at;
    if (k > 0u) { x[(k - 1u) % 3u] += select(-(*b).r, (*b).r, k > 3u); }
    if (kindAt(x) != LIQUID) { continue; }
    let i = node(cellOf(x)); let t = seen[i].x; let m = held(i, MAIN);
    let most = 0.1 * m * world.kind[MAIN].heatLiquid * abs(t - ts) / l;
    var dm = clamp(area / 7 * film(2 * (*b).r) * (t - ts) * world.dt / l, -most, most);
    if (k == 0u) { dm += extra; }
    swallow(b, i, DENSE, MAIN, clamp(dm, -max((*b).gas.kg[MAIN], 0f) / 7, 0.05 * m), ts);
  }
}
// Пузырь берёт из счёта клетки (минус – отдаёт) вещество вместе с его теплом.
fn swallow(b: ptr<function, Bubble>, i: u32, home: u32, k: u32, kg: f32, t: f32) {
  let n = fair(kg / kgUnit(), i + k); let u = f32(n) * kgUnit();
  if (n == 0) { return; }
  post(i, home, k, -n); (*b).gas.kg[k] += u;
  let q = fair(u * gasHeat(k, t) / world.joule, i); post(i, home, HEAT, -q); (*b).gas.heat += f32(q) * world.joule;
}
// Пузыря больше нет: всё, что в нём было, переходит клетке до последней крупицы.
fn pourOut(b: Bubble, i: u32, home: u32) {
  for (var k = 0u; k < world.kinds; k++) { if (b.gas.kg[k] != 0) { post(i, home, k, i32(round(b.gas.kg[k] / kgUnit()))); } }
  post(i, home, HEAT, i32(round(b.gas.heat / world.joule)));
}
