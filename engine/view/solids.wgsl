// Мир из твёрдых тел: луч встречает их форму точно. Клетки только подсказывают, кого спросить.
@group(0) @binding(15) var<storage, read> body: array<Body>;
@group(0) @binding(16) var<storage, read> shape: array<vec4f>;
@group(0) @binding(17) var<storage, read> nest: array<u32>;
@group(0) @binding(19) var<storage, read> seams: array<u32>;   // по номеру грани: тело, что продолжает это за ней, с единицы
@group(0) @binding(20) var<storage, read> rests: array<vec4f>; // по номеру тела: где его середина была в целом бруске
var<private> inside_: u32; // в каком теле луч, когда он в твёрдом, и какое встретил последним
struct Way { in_: f32, out: f32, enters: vec3f, leaves: vec3f, gate: u32 } // gate – которой гранью выходит
// Где прямая входит в тело и где выходит, и какими гранями; in_ > out – мимо.
fn along_(b: Body, p: vec3f, d: vec3f) -> Way {
  var w = Way(-1e9, 1e9, vec3f(0), vec3f(0), 0u); let o = p - b.at; let t = -dot(o, d); let far = dot(o, o) - t * t; if (far > b.reach * b.reach) { w.in_ = 2e9; return w; }
  if (b.rings > 0) { return grown(b, p, d); }
  if (heaps_(b)) { return heaped(b, p, d); } if (pours_(b)) { return poured_(b, p, d); } if (orbs_(b)) { return orbed(b, p, d); }
  if (b.planes.y == 0) { let h = sqrt(b.round * b.round - far); w.in_ = t - h; w.out = t + h; w.enters = (o + d * w.in_) / b.round; w.leaves = (o + d * w.out) / b.round; return w; }
  let q = back(b.turn, o); let e = back(b.turn, d);
  for (var k = 0u; k < b.planes.y; k++) {
    let s = shape[b.planes.x + k]; let deep = dot(s.xyz, q) - s.w; let slope = dot(s.xyz, e); if (abs(slope) < 1e-7) { if (deep > 0) { w.in_ = 2e9; return w; } continue; }
    let x = -deep / slope; if (slope < 0) { if (x > w.in_) { w.in_ = x; w.enters = s.xyz; } } else if (x < w.out) { w.out = x; w.leaves = s.xyz; w.gate = b.planes.x + k; }
  }
  w.enters = turned(b.turn, w.enters); w.leaves = turned(b.turn, w.leaves); return w;
}
// --- тело из клеток: подтаяло или намёрзло ---
// Клеток b.edges.x × b.edges.y × b.rings, стороной b.spin.x, угол – b.speed, в осях тела. В каждой – сколько в ней твёрдого; по четыре в строке shape. Поверхность там, где половина.
fn cellIn(b: Body, c: vec3i) -> f32 { let n = vec3i(vec2i(b.edges), i32(b.rings)); if (any(c < vec3i(0)) || any(c >= n)) { return 0f; } let i = u32(c.x + n.x * (c.y + n.y * c.z)); return shape[b.planes.x + i / 4u][i % 4u]; }
// Летящее сыпучее: клетки – каким оно было, а между тем и этим одна кривая, по b.spin.z значений до b.spin.y: с какого расстояния от середины начало то, что теперь на этом.
fn flies(b: Body) -> bool { return b.rings > 0 && b.spin.z > 0; }
fn began(b: Body, q: vec3f) -> vec3f {
  let r = length(q); let g = clamp(r / b.spin.y, 0, 1 - 1e-5) * (b.spin.z - 1); let c = u32(g); let first = b.planes.x + (b.edges.x * b.edges.y * b.rings + 3u) / 4u; let i = c + 1u; let one = shape[first + c / 4u][c % 4u]; let two = shape[first + i / 4u][i % 4u]; return q * (mix(one, two, g - f32(c)) / max(r, 1e-6));
}
fn filled(b: Body, here: vec3f) -> f32 {
  var q = here; if (flies(b)) { q = began(b, here); }
  let g = (q - b.speed) / b.spin.x - 0.5; let c = vec3i(floor(g)); let f = g - vec3f(c); var v: array<f32, 4>;
  for (var k = 0; k < 4; k++) { let o = c + vec3i(0, k & 1, k >> 1); v[k] = mix(cellIn(b, o), cellIn(b, o + vec3i(1, 0, 0)), f.x); } return mix(mix(v[0], v[1], f.y), mix(v[2], v[3], f.y), f.z) - 0.5;
}
fn risen(b: Body, q: vec3f) -> vec3f { var g = vec3f(0); for (var a = 0u; a < 3u; a++) { var e = vec3f(0); e[a] = 0.5 * b.spin.x; g[a] = filled(b, q - e) - filled(b, q + e); } return turned(b.turn, normalize(g + vec3f(0, 1e-9, 0))); }
const STRIDE = 0.7; // шаг вдоль луча, клеток: мельче самой тонкой корки, какую клетки держат
// Первое место, где луч входит в летящее. Чем ближе к середине, тем теснее прежние клетки, тем мельче шаг.
fn flown(b: Body, q: vec3f, e: vec3f, start: f32, last: f32, face: vec3f) -> Way {
  var w = Way(2e9, 1e9, vec3f(0), vec3f(0), 0u); var t = start; var was = filled(b, q + e * t); if (was > 0 && t > 0) { w.in_ = t; w.out = 2e9; w.enters = select(risen(b, q + e * t), face, any(face != vec3f(0))); return w; }
  for (var k = 0; k < 400 && t < last; k++) {
    let x = q + e * t; let tight = clamp(length(x) / max(length(began(b, x)), 1e-6), 0.25, 1); let next = t + STRIDE * b.spin.x * tight; let now = filled(b, q + e * next);
    if (now > 0 && was <= 0) { let hi = mix(t, next, clamp(was / (was - now), 0.05, 0.95)); w.in_ = hi; w.out = 2e9; w.enters = risen(b, q + e * hi); return w; } was = now; t = next;
  }
  return w;
}
// Первый отрезок пути внутри тела, что кончается впереди.
fn grown(b: Body, p: vec3f, d: vec3f) -> Way {
  var w = Way(2e9, 1e9, vec3f(0), vec3f(0), 0u); let q = back(b.turn, p - b.at); let e = back(b.turn, d); let h = b.spin.x; let turn = 1 / select(e, vec3f(1e-9), abs(e) < vec3f(1e-9));
  let one = (b.speed - q) * turn; let two = (b.speed + vec3f(vec2f(b.edges), f32(b.rings)) * h - q) * turn; let low = min(one, two); let high = max(one, two); var t = max(max(low.x, max(low.y, low.z)), 0f); let last = min(high.x, min(high.y, high.z)); if (t >= last && !flies(b)) { return w; }
  if (flies(b)) { let box1 = (b.ease - q) * turn; let box2 = (b.skew - q) * turn; let from_ = min(box1, box2); let to = max(box1, box2); let wall = max(from_.x, max(from_.y, from_.z)); t = max(wall, 0f); let end = min(to.x, min(to.y, to.z)); if (t >= end) { return w; } return flown(b, q, e, t, end, select(vec3f(0), -e, t == wall)); }
  var was = filled(b, q + e * t); var in_ = was > 0; if (in_) { w.in_ = t; w.enters = risen(b, q + e * t); } let step = STRIDE * h;
  for (var k = 0; k < 400 && t < last; k++) {
    let next = min(t + step, last); let now = select(filled(b, q + e * next), -0.5, next == last); if ((now > 0) == in_) { t = next; was = now; continue; }
    var lo = t; var hi = next; var a = was; var c = now; for (var s = 0; s < 4; s++) { let mid = mix(lo, hi, clamp(a / (a - c), 0.05, 0.95)); let v = filled(b, q + e * mid); if ((v > 0) == in_) { lo = mid; a = v; } else { hi = mid; c = v; } }
    if (!in_) { w.in_ = hi; w.enters = risen(b, q + e * hi); in_ = true; } else { if (hi > SLIT * 2) { w.out = hi; w.leaves = risen(b, q + e * hi); return w; } w.in_ = 2e9; in_ = false; }
    t = next; was = now;
  }
  if (in_) { w.out = last; w.leaves = d; } return w;
}
// --- куча: песок между двумя картами высот ---
// Столбиков b.edges.x × b.edges.y, стороной b.spin.x, в осях карты: y – против тяги. В каждом – откуда и докуда песок. Угол карты – b.speed от середины, песок не дальше b.spin.y от неё вверх и вниз.
// Между серединами столбиков обе высоты меняются ровно. Комната – от b.ease до b.skew от середины, в осях мира: у стены карта кончается лесенкой, песок – ровно.
const EDGE = 1e-3; // м: слой тоньше зерна – это голый пол
fn pairIn(b: Body, c: vec2i) -> vec2f { let q = vec2u(clamp(c, vec2i(0), vec2i(b.edges) - 1)); let i = q.x + b.edges.x * q.y; let v = shape[b.planes.x + i / 2u]; return select(v.xy, v.zw, (i & 1u) == 1u) - vec2f(0, EDGE); }
// Где на отрезке (0, far] разность высот A + B·τ + C·τ² меняет знак: вниз (down) или вверх. Нет – 1e9.
fn turning(A: f32, B: f32, C: f32, far: f32, down: bool) -> f32 {
  let s = select(1f, -1f, down); var best = 1e9; var x = vec2f(1e9);
  if (abs(C) < 1e-6) { if (abs(B) > 1e-9) { x.x = -A / B; } } else { let D = B * B - 4 * A * C; if (D < 0) { return best; } let z = -0.5 * (B + select(-1f, 1f, B >= 0) * sqrt(D)); x = vec2f(z / C, select(1e9, A / z, abs(z) > 1e-12)); }
  for (var k = 0; k < 2; k++) { if (x[k] > 0 && x[k] <= far && x[k] < best && (B + 2 * C * x[k]) * s > 0) { best = x[k]; } } return best;
}
fn heaped(b: Body, p: vec3f, d: vec3f) -> Way {
  var w = Way(2e9, 1e9, vec3f(0), vec3f(0), 0u); let h = b.spin.x; let q = back(b.turn, p - b.at) - b.speed; let e = back(b.turn, d); let safe = select(e, vec3f(1e-9), abs(e) < vec3f(1e-9)); let turn = 1 / safe;
  let near = vec3f(0, -b.speed.y - b.spin.y, 0); let size = vec3f(f32(b.edges.x) * h, -b.speed.y + b.spin.y, f32(b.edges.y) * h); let one = (near - q) * turn; let two = (size - q) * turn; let low = min(one, two); let high = max(one, two);
  let over = 1 / select(d, vec3f(1e-9), abs(d) < vec3f(1e-9)); let first_ = (b.ease - (p - b.at)) * over; let second = (b.skew - (p - b.at)) * over; let in_ = min(first_, second); let out = max(first_, second); // стены комнаты
  let wall = max(in_.x, max(in_.y, in_.z)); var t = max(max(max(low.x, max(low.y, low.z)), wall), 0f); let last = min(min(high.x, min(high.y, high.z)), min(out.x, min(out.y, out.z))); if (t >= last) { return w; }
  let g = (q.xz + e.xz * t) / h - 0.5; var c = vec2i(floor(g)); let step = vec2i(sign(safe.xz)); let wide = abs(turn.xz) * h; var next = ((vec2f(c) + max(vec2f(step), vec2f(0)) + 0.5) * h - q.xz) * turn.xz;
  for (var k = 0u; k < b.edges.x + b.edges.y + 2u && t < last; k++) {
    let to = min(min(next.x, next.y), last); let a = pairIn(b, c); let s = pairIn(b, c + vec2i(1, 0)) - a; let v = pairIn(b, c + vec2i(0, 1)) - a; let m = pairIn(b, c + vec2i(1, 1)) - a - s - v;
    let f = (q.xz + e.xz * t) / h - 0.5 - vec2f(c); let r = e.xz / h; let y = q.y + e.y * t;
    // насколько луч выше низа (x) и верха (y): A + B·τ + C·τ², τ – от входа в квадрат
    let A = y - (a + s * f.x + v * f.y + m * f.x * f.y); let B = e.y - (s * r.x + v * r.y + m * (f.x * r.y + f.y * r.x)); let C = -m * r.x * r.y; let far = to - t;
    if (k == 0 && t > 0 && A.x >= 0 && A.y <= 0) { // вошли сбоку, сквозь стену комнаты
      w.in_ = t; w.out = 2e9; w.enters = select(select(vec3f(0, 0, -sign(d.z)), vec3f(0, -sign(d.y), 0), in_.y == wall), vec3f(-sign(d.x), 0, 0), in_.x == wall); return w; }
    let down = turning(A.y, B.y, C.y, far, true); let up = turning(A.x, B.x, C.x, far, false); let x = min(down, up);
    for (var n = 0; n < 2; n++) { let z = select(max(down, up), x, n == 0); if (z >= 1e9) { break; } let top = z == down; let other = A + B * z + C * z * z;
      if (select((other.y < 0), (other.x > 0), top)) { let o = f + r * z; let i = select(0, 1, top); let side = vec3f(-(s[i] + m[i] * o.y) / h, 1, -(v[i] + m[i] * o.x) / h); w.in_ = t + z; w.out = 2e9; w.enters = turned(b.turn, normalize(select(-side, side, top))); return w; } }
    t = to; if (next.x <= next.y) { c.x += step.x; next.x += wide.x; } else { c.y += step.y; next.y += wide.y; }
  }
  return w;
}
// --- куча вокруг точки ---
// Шесть граней куба, раздутого в шар, по b.edges.x клеток на сторону; на углах клеток – откуда и докуда песок вдоль луча. Те же грани и углы, что в stiff/orb.hpp. Возвращает, насколько точка x (от середины) выше низа и верха.
fn shelled(b: Body, x: vec3f) -> vec2f {
  let r = length(x); let v = x / max(r, 1e-9); let w = abs(v); let a = select(select(2u, 1u, w.y > w.x && w.y >= w.z), 0u, w.x >= w.y && w.x >= w.z); let n = b.edges.x; let big = max(w[a], 1e-9);
  let g = clamp((atan(vec2f(v[(a + 1u) % 3u], v[(a + 2u) % 3u]) / big) * 4 / PI + 1) * 0.5 * f32(n), vec2f(0), vec2f(f32(n) - 1e-3)); let c = vec2u(g); let f = g - vec2f(c); let t = (a * 2u + select(0u, 1u, v[a] < 0)) * (n + 1u) * (n + 1u) + c.x + (n + 1u) * c.y;
  return vec2f(r) - mix(mix(tipOf(b, t), tipOf(b, t + 1u), f.x), mix(tipOf(b, t + n + 1u), tipOf(b, t + n + 2u), f.x), f.y) + vec2f(0, EDGE);
}
fn tipOf(b: Body, t: u32) -> vec2f { let v = shape[b.planes.x + t / 2u]; return select(v.xy, v.zw, (t & 1u) == 1u); }
fn orbed(b: Body, p: vec3f, d: vec3f) -> Way {
  var w = Way(2e9, 1e9, vec3f(0), vec3f(0), 0u); let q = p - b.at; let over = 1 / select(d, vec3f(1e-9), abs(d) < vec3f(1e-9)); let one = (b.ease - q) * over; let two = (b.skew - q) * over; let in_ = min(one, two); let out = max(one, two); let wall = max(in_.x, max(in_.y, in_.z));
  let t0 = -dot(q, d); let half_ = sqrt(max(b.reach * b.reach - (dot(q, q) - t0 * t0), 0f)); var t = max(max(t0 - half_, wall), 0f); let last = min(t0 + half_, min(out.x, min(out.y, out.z))); if (t >= last) { return w; }
  var was = shelled(b, q + d * t); if (t > 0 && t == wall && was.x >= 0 && was.y <= 0) { w.in_ = t; w.out = 2e9; w.enters = select(select(vec3f(0, 0, -sign(d.z)), vec3f(0, -sign(d.y), 0), in_.y == wall), vec3f(-sign(d.x), 0, 0), in_.x == wall); return w; }
  let fine = b.reach / f32(b.edges.x); var inside = was.x >= 0 && was.y <= 0;
  for (var k = 0; k < 400 && t < last; k++) {
    let far = max(max(was.y, -was.x), 0f); let next = min(t + max(far * 0.5, fine), last); let now = shelled(b, q + d * next); let is = now.x >= 0 && now.y <= 0;
    if (is && !inside) { var lo = t; var hi = next; for (var s = 0; s < 7; s++) { let mid = (lo + hi) * 0.5; let v = shelled(b, q + d * mid); if (v.x >= 0 && v.y <= 0) { hi = mid; } else { lo = mid; } }
      let x = q + d * hi; let end = shelled(b, x); let skin = end.y > -end.x; var g = vec3f(0); for (var a = 0u; a < 3u; a++) { var e = vec3f(0); e[a] = fine * 0.5; let u = shelled(b, x + e) - shelled(b, x - e); g[a] = select(-u.x, u.y, skin); }
      w.in_ = hi; w.out = 2e9; w.enters = normalize(g); return w; }
    inside = is; was = now; t = next;
  }
  return w;
}
// --- струя сыпучего: труба, что книзу сужается ---
// Рядов b.edges.y через b.spin.x вниз от верха; в ряду середина (по x и z) и радиус. Между рядами – косой конус: корень точный. Ящик вокруг – b.speed в обе стороны.
fn poured_(b: Body, p: vec3f, way_: vec3f) -> Way {
  var w = Way(2e9, 1e9, vec3f(0), vec3f(0), 0u); let q = back(b.turn, p - b.at); let d = back(b.turn, way_); let turn = 1 / select(d, vec3f(1e-9), abs(d) < vec3f(1e-9)); let one = (-b.speed - q) * turn; let two = (b.speed - q) * turn; let low = min(one, two); let high = max(one, two);
  var t = max(max(low.x, max(low.y, low.z)), 0f); let last = min(high.x, min(high.y, high.z)); if (t >= last) { return w; }
  let h = b.spin.x; let top = b.speed.y; var c = clamp(i32(floor((top - q.y - d.y * t) / h)), 0, i32(b.edges.y) - 2); let way = select(1, -1, d.y > 0);
  for (var k = 0u; k < b.edges.y && t < last && c >= 0 && c < i32(b.edges.y) - 1; k++) {
    let y = top - f32(c) * h; let to = min(last, select(last, (select(y - h, y, d.y > 0) - q.y) * turn.y, abs(d.y) > 1e-6)); let a = shape[b.planes.x + u32(c)].xyz; let z = shape[b.planes.x + u32(c) + 1u].xyz;
    if (a.z > 0 && z.z > 0) {
      let s = (z - a) / h; let down = y - q.y; let m = a + s * down; let o = vec3f(q.x - m.x, q.z - m.y, m.z); let r = vec3f(d.x + s.x * d.y, d.z + s.y * d.y, -s.z * d.y); // середина и радиус вдоль луча
      let A = dot(r.xy, r.xy) - r.z * r.z; let B = dot(o.xy, r.xy) - o.z * r.z; let C = dot(o.xy, o.xy) - o.z * o.z; let D = B * B - A * C;
      if (k == 0 && t > 0 && length(o.xy + r.xy * t) < o.z + r.z * t) { w.in_ = t; w.out = 2e9; w.enters = turned(b.turn, vec3f(0, -sign(d.y), 0)); return w; }
      if (D > 0 && A > 0) { let x = (-B - sqrt(D)) / A; if (x >= t - 1e-6 && x <= to) { let n = o.xy + r.xy * x; w.in_ = x; w.out = 2e9; w.enters = turned(b.turn, normalize(vec3f(n.x, dot(n, s.xy) + (o.z + r.z * x) * s.z, n.y))); return w; } }
    }
    t = to; c += way;
  }
  return w;
}
// Ближайшее тело из списка. Точка бывает уже внутри соседнего осколка: они касаются, а луч отступил от грани – тогда входим сразу.
fn listed(head: u32, p: vec3f, d: vec3f, was: Hit) -> Hit {
  var out = was; var e = nest[head];
  while (e != 0) { let k = nest[LISTS + e * 2u]; let w = along_(body[k], p, d); if (w.in_ < w.out && w.out > SLIT && w.in_ < out.t) { out.t = max(w.in_, 0f); out.n = w.enters; inside_ = k; out.into = HARD; } e = nest[LISTS + e * 2u + 1u]; }
  return out;
}
fn seek(p: vec3f, d: vec3f, end: f32) -> Hit {
  var out = listed(1u, p, d, Hit(end, 9u, vec3f(0), p)); let cell = nestCell(); let turn = 1 / select(d, vec3f(1e-9), abs(d) < vec3f(1e-9));
  let one = -p * turn; let two = (vec3f(NEST) * cell - p) * turn; let low = min(one, two); let high = max(one, two); let from_ = max(max(low.x, max(low.y, low.z)), 0f); let to = min(high.x, min(high.y, high.z)); if (from_ >= to) { return out; }
  var c = clamp(vec3i(floor((p + d * from_) / cell)), vec3i(0), vec3i(NEST) - 1); let step = vec3i(sign(turn)); let wide = abs(turn) * cell; var next = ((vec3f(c) + max(vec3f(step), vec3f(0))) * cell - p) * turn;
  for (var k = 0u; k < NEST.x + NEST.y + NEST.z; k++) {
    out = listed(nestAt(vec3u(c)), p, d, out); let near = min(next.x, min(next.y, next.z)); if (out.t <= near) { break; }
    if (next.x <= near) { c.x += step.x; next.x += wide.x; } else if (next.y <= near) { c.y += step.y; next.y += wide.y; } else { c.z += step.z; next.z += wide.z; }
    if (any(c < vec3i(0)) || any(c >= vec3i(NEST))) { break; }
  }
  return out;
}
fn heaps_(b: Body) -> bool { return b.edges.x > 0 && b.edges.y > 0 && b.rings == 0; }
fn orbs_(b: Body) -> bool { return b.edges.x > 0 && b.edges.y == 0 && b.rings == 0; }
fn grains_(b: Body) -> bool { return heaps_(b) || pours_(b) || orbs_(b) || flies(b); }
fn pours_(b: Body) -> bool { return b.edges.x == 0 && b.edges.y > 0 && b.rings == 0; }
fn throughBody(p: vec3f, d: vec3f, m: u32, end: f32) -> Hit {
  var out = Hit(end, 9u, vec3f(0), p);
  if (m == VOID) {
    out = seek(p, d, end);
    if (out.into == 9u) { return out; } let kind = u32(body[inside_].kind); out.into = select(HARD, DARK, grains_(body[inside_]) || eye.kinds[kind].w > 0); if (out.into == HARD) { core = kind; }
  } else {
    // Блоки одного целого тела стоят вплотную, и границы между ними нет: луч переходит из одного в другой.
    var w = along_(body[inside_], p, d); for (var k = 0; k < THROUGH && w.out < end && body[inside_].planes.y > 0; k++) { let next = seams[w.gate]; if (next == 0) { break; } inside_ = next - 1; let was = w; w = along_(body[inside_], p, d); if (w.in_ > w.out || w.out < was.out) { w = was; break; } }
    let long = clamp(w.out, 0f, end); let mist = eye.mists[core / 4u][core % 4u];
    if (mist > 0) { for (var k = 0; k < PARTS; k++) { scatter(mist, long / f32(PARTS), p + d * long * (f32(k) + 0.5) / f32(PARTS), d, eye.kinds[core].rgb, 1f, vec2f(0, 0.15), true); } }
    if (w.out >= end) { return out; } out.t = max(w.out, 0f); out.n = -w.leaves; out.into = VOID;
  }
  out.x = p + d * out.t; return out;
}
const SLIT = 1e-5; // м: тело, из которого луч только что вышел, второй раз не встречаем
const THROUGH = 48; // блоков на пути луча в одном теле не больше
const PARTS = 4; // на столько отрезков делим путь в мутном: свет вдоль него разный
// Каким глаз видит непрозрачное в точке x. Температура у тела одна, средняя: её процессор кладёт на место трения (grips). Место в самом теле известно, поэтому рисунок едет и вертится вместе с ним.
fn faceOfBody(x: vec3f, n: vec3f) -> Face {
  let b = body[inside_]; let kind = u32(b.kind); let plain = eye.kinds[kind]; let which = u32(eye.drawn[kind / 4u][kind % 4u]);
  var own = rests[inside_].xyz + back(b.turn, x - b.at); let foot = footOf(length(x - eye.at)); var relief = n; if (pours_(b)) { let y = b.speed.y - own.y; own.y = (sqrt(b.spin.y * b.spin.y + 2 * b.spin.z * y) - b.spin.y) / b.spin.z - b.round; } if (flies(b)) { own = began(b, own); } if (grains_(b)) { relief = turned(b.turn, bumpy(which, back(b.turn, n), own, foot)); }
  return Face(vec4f(grainOf(which, plain.rgb, own, foot), plain.w), b.grips, relief);
}
