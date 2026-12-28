@group(0) @binding(2) var<storage, read> place: array<vec4f>;
@group(0) @binding(3) var<storage, read> mixes: array<f32>; // по двенадцать чисел: восемь масс, тепло, застыла ли
@group(0) @binding(4) var<storage, read> seen: array<vec4f>;
@group(0) @binding(5) var<storage, read> room: array<vec4f>; // x: 1 – стенка
@group(0) @binding(6) var<storage, read> shape: array<vec4f>; // грани частиц твёрдого, см. ways/gpu/face
fn put(i: u32, v: f32) { atomicAdd(&heap[i], i32(round(v * ONE))); }
// Наполненность в точке – та же, по которой рисуется большая вода.
fn level(x: vec3f) -> f32 {
  let g = clamp(x / field.size - 0.5, vec3f(0), vec3f(field.cells) - 1.001); let b = vec3u(g); let f = g - vec3f(b); let m = field.cells + 1u; var s = 0f;
  for (var k = 0u; k < 8u; k++) { let o = vec3u(k & 1u, (k >> 1u) & 1u, k >> 2u); let w = mix(1 - f, f, vec3f(o)); let q = min(b + o, field.cells - 1u); s += w.x * w.y * w.z * seen[q.x + m.x * (q.y + m.y * q.z)].w; }
  return s;
}
// Видна ли частица жидкости сама: у самой большой воды 0, она уже нарисована; дальше клетки от неё 1.
fn drop(x: vec3f) -> f32 {
  let l = level(x); if (l > 0.5) { return 0f; } let h = field.size; var g = vec3f(0);
  for (var a = 0u; a < 3u; a++) { var e = vec3f(0); e[a] = h; g[a] = 0.5 * (level(x + e) - level(x - e)); }
  let s = smoothstep(0.5, 1f, (0.5 - l) / max(length(g), 0.001)); return select(0f, s, s > 0.5);
}
fn lay(x: vec3f, firm: bool, one: f32) { // у жидкости – насколько видна; у твёрдого – доля чужого
  let c = vec3i(floor(x));
  for (var k = 0; k < 27; k++) {
    let q = c + vec3i(k % 3, (k / 3) % 3, k / 9) - 1; if (any(q < vec3i(0)) || any(q >= vec3i(many()))) { continue; }
    let to = x - vec3f(q) - 0.5; let near = 1 - dot(to, to) / 2.25; if (near <= 0) { continue; }
    let w = near * near * near; let i = spot(vec3u(q)) + select(WET, FIRM, firm);
    put(i, w); for (var a = 0u; a < 3u; a++) { put(i + 1u + a, w * to[a]); }
    put(i + 4u, w * one);
  }
}
// Узлам вокруг: насколько они снаружи этой грани. Из острых верна та, за которую узел вышел дальше: так сходятся рёбра. Талые усредняются: таяние заглаживает.
const OFFSET = 8f; // ноль в накопителе занят: он значит, что граней здесь нет
fn plane(x: vec3f, n: vec3f, far: f32, melted: bool) {
  let c = vec3i(floor(x));
  for (var k = 0; k < 125; k++) {
    let q = c + vec3i(k % 5, (k / 5) % 5, k / 25) - 2; if (any(q < vec3i(0)) || any(q >= vec3i(many()))) { continue; }
    let to = vec3f(q) + 0.5 - x; if (dot(to, to) > 4.4) { continue; }
    let out = dot(to, n) - far; let i = spot(vec3u(q)) + FIRM + 5u; let w = (1 - dot(to, to) / 4.4) * (1 - dot(to, to) / 4.4);
    if (melted) { put(i + 1u, w); put(i + 2u, w * out); } else { atomicMax(&heap[i], i32((out + OFFSET) * ONE)); }
  }
}
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; if (p >= field.count || place[p].y < -500) { return; }
  let firm = mixes[p * 12u + 9u] > 0; var one = 0f; if (!firm) { one = drop(place[p].xyz); if (one <= 0) { return; } }
  var kilos = 0f; var main_ = 0f; for (var k = 0u; k < 8u; k++) { let kg = mixes[p * 12u + k]; kilos += kg; main_ += kg * field.main[k / 4u][k % 4u]; }
  if (kilos <= 0) { return; }
  let x = place[p].xyz / field.size * f32(field.fine);
  if (firm) { one = 1 - main_ / kilos; } lay(x, firm, one);
  if (firm) { let f = shape[p]; let l = length(f.xyz); if (l > 0) {
    let n = f.xyz / l; let far = f.w / field.size * f32(field.fine); let edge = x + n * (far + 0.3); let c = vec3i(floor(edge / f32(field.fine)));
    // Грань, прижатая к стенке, не видна: между ними нет воздуха.
    let m = vec3i(field.cells) + 1; let shut = max(abs(n.x), max(abs(n.y), abs(n.z))) > 0.95 && all(c >= vec3i(0)) && all(c < vec3i(field.cells)) && room[c.x + m.x * (c.y + m.y * c.z)].x == 1;
    if (!shut) { plane(x, n, far, l > 2.5); }
  } }
  // У стенки вещество продолжается своим отражением: иначе поверхность не доходила бы до стенки и рвалась пятнами.
  let own = vec3i(floor(place[p].xyz / field.size)); let m = vec3i(field.cells) + 1; let fine = f32(field.fine);
  for (var a = 0u; a < 3u; a++) { for (var s = 0; s < 2; s++) {
    var q = own; q[a] += s * 2 - 1; if (any(q < vec3i(0)) || any(q >= vec3i(field.cells)) || room[q.x + m.x * (q.y + m.y * q.z)].x != 1) { continue; }
    let face = f32(own[a] + s) * fine; if (abs(x[a] - face) > 1.5) { continue; } var twin = x; twin[a] = 2 * face - x[a]; lay(twin, firm, one);
  } }
}
