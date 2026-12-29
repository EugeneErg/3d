@group(0) @binding(3) var<storage, read> place: array<vec4f>;
@group(0) @binding(4) var<storage, read> mixes: array<f32>; // по двенадцать чисел: восемь масс, тепло, застыла ли
@group(0) @binding(5) var<storage, read> seen: array<vec4f>;
@group(0) @binding(6) var<storage, read> room: array<vec4f>; // x: 1 – стенка
@group(0) @binding(7) var<storage, read> shape: array<vec4f>; // грани частиц твёрдого, см. ways/gpu/face
override task = 0; // 0 – тонкая жидкость складывает, как она лежит; 1 – рисуем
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
// Отмечает клетки, которых коснулась поверхность. x и reach – в узлах.
fn mark(x: vec3f, reach: vec3f) {
  let f = f32(field.fine); let lo = vec3i(max(floor((x - reach - 1) / f), vec3f(0))); let hi = vec3i(min(floor((x + reach + 1) / f), vec3f(field.cells) - 1));
  for (var z = lo.z; z <= hi.z; z++) { for (var y = lo.y; y <= hi.y; y++) { for (var u = lo.x; u <= hi.x; u++) { atomicOr(&near[yard(vec3u(vec3i(u, y, z)))], 1); } } }
}
fn lay(x: vec3f, warm: f32) {
  let c = vec3i(floor(x)); mark(x, vec3f(2));
  for (var k = 0; k < 27; k++) {
    let q = c + vec3i(k % 3, (k / 3) % 3, k / 9) - 1; if (any(q < vec3i(0)) || any(q >= vec3i(many()))) { continue; }
    let to = x - vec3f(q) - 0.5; let near_ = 1 - dot(to, to) / 2.25; if (near_ <= 0) { continue; }
    let w = near_ * near_ * near_; let i = spot(vec3u(q)) + FIRM;
    put(i, w); for (var a = 0u; a < 3u; a++) { put(i + 1u + a, w * to[a]); } put(i + 4u, w * warm);
  }
}
// Чей узел: того куска, чья частица к нему ближе. Чужая грань его не режет, иначе касающиеся куски выедали бы друг друга.
fn whose(p: u32) -> i32 { return i32(abs(mixes[p * MIX + KIN])) % i32(BODIES); }
// Из чего частица: чего в ней больше.
fn made(p: u32) -> i32 { var n = 0u; for (var k = 1u; k < 8u; k++) { if (mixes[p * MIX + k] > mixes[p * MIX + n]) { n = k; } } return i32(n); }
fn claim(x: vec3f, who: i32, kind: i32) {
  let c = vec3i(floor(x));
  for (var k = 0; k < 27; k++) {
    let q = c + vec3i(k % 3, (k / 3) % 3, k / 9) - 1; if (any(q < vec3i(0)) || any(q >= vec3i(many()))) { continue; }
    let to = x - vec3f(q) - 0.5; let near_ = 1 - dot(to, to) / 2.25; if (near_ <= 0) { continue; } atomicMax(&heap[spot(vec3u(q)) + FIRM + OWNS], (i32(near_ * ONE) * 8 + kind) * i32(BODIES) + who);
  }
}
// Узлам вокруг: насколько они снаружи этой грани. Из острых верна та, за которую узел вышел дальше: так сходятся рёбра. Талые усредняются: таяние заглаживает.
const OFFSET = 8f; // ноль в накопителе занят: он значит, что граней здесь нет
fn plane(x: vec3f, n: vec3f, far: f32, melted: bool, who: i32, p: i32) {
  let c = vec3i(floor(x));
  for (var k = 0; k < 125; k++) {
    let q = c + vec3i(k % 5, (k / 5) % 5, k / 25) - 2; if (any(q < vec3i(0)) || any(q >= vec3i(many()))) { continue; }
    let to = vec3f(q) + 0.5 - x; if (dot(to, to) > 4.4) { continue; }
    let own = spot(vec3u(q)) + FIRM; let keeper = atomicLoad(&heap[own + OWNS]); if (keeper > 0 && keeper % i32(BODIES) != who) { continue; }
    let out = dot(to, n) - far; let i = own + 5u; let w = (1 - dot(to, to) / 4.4) * (1 - dot(to, to) / 4.4);
    if (melted) { put(i + 1u, w); put(i + 2u, w * out); for (var a = 0u; a < 3u; a++) { put(own + TURNS + a, w * n[a]); } } else { atomicMax(&heap[i], i32(clamp((out + AWAY0) * AWAY, 0f, 4095f)) * PARTY + p); }
  }
}
// Как лежит тонкая жидкость вокруг частицы: нитью, плёнкой или каплей. Складываем её места по соседним клеткам и берём главные оси (Yu и Turk, 2013).
fn note(x: vec3f) {
  let g = x / field.size; let c = min(vec3u(g), field.cells - 1u); let i = yard(c); let d = g - vec3f(c) - 0.5; mark(x / field.size * f32(field.fine), vec3f(0));
  atomicAdd(&near[i + 1u], 1); for (var a = 0u; a < 3u; a++) { atomicAdd(&near[i + 2u + a], i32(d[a] * ONE)); atomicAdd(&near[i + 5u + a], i32(d[a] * d[a] * ONE)); atomicAdd(&near[i + 8u + a], i32(d[a] * d[(a + 1u) % 3u] * ONE)); }
}
fn told(i: u32) -> f32 { return f32(atomicLoad(&near[i])) / ONE; }
struct Axes { v: mat3x3f, l: vec3f }
// Собственные оси симметричной таблицы, вращениями Якоби. e: xy, yz, zx.
fn axes(d: vec3f, e: vec3f) -> Axes {
  var a = mat3x3f(vec3f(d.x, e.x, e.z), vec3f(e.x, d.y, e.y), vec3f(e.z, e.y, d.z)); var v = mat3x3f(vec3f(1, 0, 0), vec3f(0, 1, 0), vec3f(0, 0, 1));
  for (var n = 0; n < 12; n++) {
    let p = u32(n % 3); let q = (p + 1u) % 3u; let o = a[q][p]; if (abs(o) < 1e-7) { continue; }
    let h = 0.5 * atan2(2 * o, a[p][p] - a[q][q]); let c = cos(h); let s = sin(h); var r = mat3x3f(vec3f(1, 0, 0), vec3f(0, 1, 0), vec3f(0, 0, 1));
    r[p][p] = c; r[p][q] = s; r[q][p] = -s; r[q][q] = c; a = transpose(r) * a * r; v = v * r;
  }
  return Axes(v, vec3f(a[0][0], a[1][1], a[2][2]));
}
fn thread(x: vec3f) {
  let g = x / field.size - 0.5; let b = vec3i(floor(g)); let f = g - vec3f(b); var n = 0f; var m = vec3f(0); var d = vec3f(0); var e = vec3f(0);
  for (var k = 0; k < 8; k++) {
    let o = vec3i(k & 1, (k >> 1) & 1, k >> 2); let q = b + o; if (any(q < vec3i(0)) || any(q >= vec3i(field.cells))) { continue; }
    let w3 = mix(1 - f, f, vec3f(o)); let w = w3.x * w3.y * w3.z; let i = yard(vec3u(q)); let one = f32(atomicLoad(&near[i + 1u])); if (one == 0) { continue; }
    let s = vec3f(told(i + 2u), told(i + 3u), told(i + 4u)); let r = vec3f(o) - f;
    n += w * one; m += w * (s + one * r); d += w * (vec3f(told(i + 5u), told(i + 6u), told(i + 7u)) + 2 * s * r + one * r * r);
    e += w * (vec3f(told(i + 8u), told(i + 9u), told(i + 10u)) + s * r.yzx + s.yzx * r + one * r * r.yzx);
  }
  if (n <= 0) { return; } m /= n; d = d / n - m * m; e = e / n - m * m.yzx;
  let t = axes(d, e); let spread = sqrt(max(t.l, vec3f(0))); let long = min(vec3f(1), 3.464 * spread); // так широка полоса с таким разбросом; шире окна не видно
  // Во сколько раз воды меньше, чем места, по которому она раскидана. Лишнее снимаем с тонких сторон: нить тоньшает, но не рвётся.
  let full = clamp(n / 8 / max(long.x * long.y * long.z, 1e-6), 0f, 1f); 
  // Полутолщина ровного тела по разбросу: у полосы √3, у нити √4, у капли √5 – корень из числа тонких сторон плюс два.
  let slim = dot(vec3f(1), 1 - long); var a = max(sqrt(2 + max(slim, 1f)) * spread, vec3f(0.05)); let thin = 1 / (a * a); a *= pow(vec3f(full), thin / (thin.x + thin.y + thin.z));
  // Тоньше шага узлов не нарисовать: плёнку – полшага в каждую сторону, нить – наискосок, каплю – до угла.
  let wide = dot(vec3f(1), select(vec3f(0), vec3f(1), a > vec3f(0.6))); a = max(a, vec3f(select(select(0.435, 0.355, wide > 0.5), 0.25, wide > 1.5)));
  let fine = f32(field.fine); let at = (x / field.size + t.v * ((transpose(t.v) * m) * (1 - long))) * fine; a *= fine; let small = min(a.x, min(a.y, a.z));
  let reach = min(sqrt(t.v[0] * t.v[0] * a.x * a.x + t.v[1] * t.v[1] * a.y * a.y + t.v[2] * t.v[2] * a.z * a.z) + 1, vec3f(3)); mark(at, reach);
  let lo = vec3i(max(floor(at - reach), vec3f(0))); let hi = vec3i(min(floor(at + reach), vec3f(many()) - 1));
  for (var z = lo.z; z <= hi.z; z++) { for (var y = lo.y; y <= hi.y; y++) { for (var u = lo.x; u <= hi.x; u++) {
    let to = transpose(t.v) * (vec3f(vec3i(u, y, z)) + 0.5 - at); let l = length(to / a); let in_ = (1 - l) * mix(small, length(to) / max(l, 0.001), min(l, 1f)); if (in_ < -1.5) { continue; }
    atomicMax(&heap[spot(vec3u(vec3i(u, y, z))) + WET], i32((in_ + OFFSET) * ONE));
  } } }
}
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; if (p >= field.count || place[p].y < -500) { return; }
  let x = place[p].xyz; let firm = mixes[p * MIX + FORM] > 0;
  if (!firm) { if (drop(x) > 0) { if (task == 0) { note(x); } else { thread(x); } } return; }
  if (!freezes) { return; } if (task == 0) { claim(x / field.size * f32(field.fine), whose(p), made(p)); return; }
  let g = x / field.size * f32(field.fine); let c1 = min(vec3u(x / field.size), field.cells - 1u); let m1 = field.cells + 1u; let warm = seen[c1.x + m1.x * (c1.y + m1.y * c1.z)].x; lay(g, warm);
  let f = shape[p * FACET]; let l = length(f.xyz); let m = vec3i(field.cells) + 1; let fine = f32(field.fine);
  if (l > 0) {
    let n = f.xyz / l; let far = f.w / field.size * fine; let c = vec3i(floor((g + n * (far + 0.3)) / fine));
    // Грань, прижатая к стенке, не видна: между ними нет воздуха.
    let shut = max(abs(n.x), max(abs(n.y), abs(n.z))) > 0.95 && all(c >= vec3i(0)) && all(c < vec3i(field.cells)) && room[c.x + m.x * (c.y + m.y * c.z)].x == 1;
    if (!shut) { plane(g, n, far, l > 2.5, whose(p), i32(p)); }
  }
  // У стенки твёрдое продолжается своим отражением: иначе поверхность не доходила бы до стенки и рвалась пятнами.
  let own = vec3i(floor(x / field.size));
  for (var a = 0u; a < 3u; a++) { for (var s = 0; s < 2; s++) {
    var q = own; q[a] += s * 2 - 1; if (any(q < vec3i(0)) || any(q >= vec3i(field.cells)) || room[q.x + m.x * (q.y + m.y * q.z)].x != 1) { continue; }
    let face = f32(own[a] + s) * fine; if (abs(g[a] - face) > 1.5) { continue; } var twin = g; twin[a] = 2 * face - g[a]; lay(twin, warm);
  } }
}
