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
  if (heaps_(b)) { return heaped(b, p, d); } if (pours_(b)) { return poured_(b, p, d); }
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
fn filled(b: Body, q: vec3f) -> f32 {
  let g = (q - b.speed) / b.spin.x - 0.5; let c = vec3i(floor(g)); let f = g - vec3f(c); var v: array<f32, 4>;
  for (var k = 0; k < 4; k++) { let o = c + vec3i(0, k & 1, k >> 1); v[k] = mix(cellIn(b, o), cellIn(b, o + vec3i(1, 0, 0)), f.x); } return mix(mix(v[0], v[1], f.y), mix(v[2], v[3], f.y), f.z) - 0.5;
}
fn risen(b: Body, q: vec3f) -> vec3f { var g = vec3f(0); for (var a = 0u; a < 3u; a++) { var e = vec3f(0); e[a] = 0.5 * b.spin.x; g[a] = filled(b, q - e) - filled(b, q + e); } return turned(b.turn, normalize(g + vec3f(0, 1e-9, 0))); }
const STRIDE = 0.7; // шаг вдоль луча, клеток: мельче самой тонкой корки, какую клетки держат
// Первый отрезок пути внутри тела, что кончается впереди.
fn grown(b: Body, p: vec3f, d: vec3f) -> Way {
  var w = Way(2e9, 1e9, vec3f(0), vec3f(0), 0u); let q = back(b.turn, p - b.at); let e = back(b.turn, d); let h = b.spin.x; let turn = 1 / select(e, vec3f(1e-9), abs(e) < vec3f(1e-9));
  let one = (b.speed - q) * turn; let two = (b.speed + vec3f(vec2f(b.edges), f32(b.rings)) * h - q) * turn; let low = min(one, two); let high = max(one, two); var t = max(max(low.x, max(low.y, low.z)), 0f); let last = min(high.x, min(high.y, high.z)); if (t >= last) { return w; }
  var was = filled(b, q + e * t); var in_ = was > 0; if (in_) { w.in_ = t; w.enters = risen(b, q + e * t); } let step = STRIDE * h;
  for (var k = 0; k < 400 && t < last; k++) {
    let next = min(t + step, last); let now = select(filled(b, q + e * next), -0.5, next == last); if ((now > 0) == in_) { t = next; was = now; continue; }
    var lo = t; var hi = next; var a = was; var c = now; for (var s = 0; s < 4; s++) { let mid = mix(lo, hi, clamp(a / (a - c), 0.05, 0.95)); let v = filled(b, q + e * mid); if ((v > 0) == in_) { lo = mid; a = v; } else { hi = mid; c = v; } }
    if (!in_) { w.in_ = hi; w.enters = risen(b, q + e * hi); in_ = true; } else { if (hi > SLIT * 2) { w.out = hi; w.leaves = risen(b, q + e * hi); return w; } w.in_ = 2e9; in_ = false; }
    t = next; was = now;
  }
  if (in_) { w.out = last; w.leaves = d; } return w;
}
// --- куча: высоты над полом ---
// Столбиков b.edges.x × b.edges.y, стороной b.spin.x, угол – b.speed, в осях тела; выше b.spin.y зёрен нет. Между серединами столбиков высота меняется ровно.
const EDGE = 1e-3; // м: слой тоньше зерна – это голый пол
fn heightIn(b: Body, c: vec2i) -> f32 { let q = vec2u(clamp(c, vec2i(0), vec2i(b.edges) - 1)); let i = q.x + b.edges.x * q.y; return shape[b.planes.x + i / 4u][i % 4u] - EDGE; }
fn patch_(b: Body, c: vec2i) -> vec4f { return vec4f(heightIn(b, c), heightIn(b, c + vec2i(1, 0)), heightIn(b, c + vec2i(0, 1)), heightIn(b, c + vec2i(1, 1))); }
// Где луч сверху входит в кучу. Внутри одного квадрата разность высот луча и поверхности – квадратный трёхчлен: корень точный.
fn heaped(b: Body, p: vec3f, d: vec3f) -> Way {
  var w = Way(2e9, 1e9, vec3f(0), vec3f(0), 0u); let h = b.spin.x; let q = back(b.turn, p - b.at) - b.speed; let e = back(b.turn, d); let safe = select(e, vec3f(1e-9), abs(e) < vec3f(1e-9)); let turn = 1 / safe;
  let size = vec3f(f32(b.edges.x) * h, b.spin.y, f32(b.edges.y) * h); let one = -q * turn; let two = (size - q) * turn; let low = min(one, two); let high = max(one, two);
  var t = max(max(low.x, max(low.y, low.z)), 0f); let last = min(high.x, min(high.y, high.z)); if (t >= last) { return w; }
  let g = (q.xz + e.xz * t) / h - 0.5; var c = vec2i(floor(g)); let step = vec2i(sign(safe.xz)); let wide = abs(turn.xz) * h; var next = ((vec2f(c) + max(vec2f(step), vec2f(0)) + 0.5) * h - q.xz) * turn.xz;
  for (var k = 0u; k < b.edges.x + b.edges.y + 2u && t < last; k++) {
    let to = min(min(next.x, next.y), last); let v = patch_(b, c);
    if (max(max(v.x, v.y), max(v.z, v.w)) >= min(q.y + e.y * t, q.y + e.y * to)) {
      let f = (q.xz + e.xz * t) / h - 0.5 - vec2f(c); let r = e.xz / h; let a = v.y - v.x; let s = v.z - v.x; let m = v.w - v.y - v.z + v.x;
      // разность = A + B·τ + C·τ², τ – от входа в квадрат
      let A = q.y + e.y * t - (v.x + a * f.x + s * f.y + m * f.x * f.y); let B = e.y - (a * r.x + s * r.y + m * (f.x * r.y + f.y * r.x)); let C = -m * r.x * r.y; var x = 1e9;
      if (A <= 0) { if (k == 0 && t > 0) { let face = select(select(vec3f(0, 0, -sign(e.z)), vec3f(0, -sign(e.y), 0), t == low.y), vec3f(-sign(e.x), 0, 0), t == low.x); return Way(t, 2e9, turned(b.turn, face), vec3f(0), 0u); } } else if (abs(C) < 1e-6) { if (B < 0) { x = -A / B; } } else { let D = B * B - 4 * A * C; if (D >= 0) { let z = -0.5 * (B + select(-1f, 1f, B >= 0) * sqrt(D)); let x1 = z / C; let x2 = A / z; x = min(select(1e9, x1, x1 > 0), select(1e9, x2, x2 > 0)); } }
      if (x <= to - t + 1e-6) { let o = f + r * x; w.in_ = t + x; w.out = 2e9; w.enters = turned(b.turn, normalize(vec3f(-(a + m * o.y) / h, 1, -(s + m * o.x) / h))); return w; }
    }
    t = to; if (next.x <= next.y) { c.x += step.x; next.x += wide.x; } else { c.y += step.y; next.y += wide.y; }
  }
  return w;
}
// --- струя сыпучего: труба, что книзу сужается ---
// Рядов b.edges.y через b.spin.x вниз от верха; в ряду середина (по x и z) и радиус. Между рядами – косой конус: корень точный. Ящик вокруг – b.speed в обе стороны.
fn poured_(b: Body, p: vec3f, d: vec3f) -> Way {
  var w = Way(2e9, 1e9, vec3f(0), vec3f(0), 0u); let q = p - b.at; let turn = 1 / select(d, vec3f(1e-9), abs(d) < vec3f(1e-9)); let one = (-b.speed - q) * turn; let two = (b.speed - q) * turn; let low = min(one, two); let high = max(one, two);
  var t = max(max(low.x, max(low.y, low.z)), 0f); let last = min(high.x, min(high.y, high.z)); if (t >= last) { return w; }
  let h = b.spin.x; let top = b.speed.y; var c = clamp(i32(floor((top - q.y - d.y * t) / h)), 0, i32(b.edges.y) - 2); let way = select(1, -1, d.y > 0);
  for (var k = 0u; k < b.edges.y && t < last && c >= 0 && c < i32(b.edges.y) - 1; k++) {
    let y = top - f32(c) * h; let to = min(last, select(last, (select(y - h, y, d.y > 0) - q.y) * turn.y, abs(d.y) > 1e-6)); let a = shape[b.planes.x + u32(c)].xyz; let z = shape[b.planes.x + u32(c) + 1u].xyz;
    if (a.z > 0 && z.z > 0) {
      let s = (z - a) / h; let down = y - q.y; let m = a + s * down; let o = vec3f(q.x - m.x, q.z - m.y, m.z); let r = vec3f(d.x + s.x * d.y, d.z + s.y * d.y, -s.z * d.y); // середина и радиус вдоль луча
      let A = dot(r.xy, r.xy) - r.z * r.z; let B = dot(o.xy, r.xy) - o.z * r.z; let C = dot(o.xy, o.xy) - o.z * o.z; let D = B * B - A * C;
      if (k == 0 && t > 0 && length(o.xy + r.xy * t) < o.z + r.z * t) { w.in_ = t; w.out = 2e9; w.enters = vec3f(0, -sign(d.y), 0); return w; }
      if (D > 0 && A > 0) { let x = (-B - sqrt(D)) / A; if (x >= t - 1e-6 && x <= to) { let n = o.xy + r.xy * x; w.in_ = x; w.out = 2e9; w.enters = normalize(vec3f(n.x, dot(n, s.xy) + (o.z + r.z * x) * s.z, n.y)); return w; } }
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
fn heaps_(b: Body) -> bool { return b.edges.x > 0 && b.rings == 0; }
fn pours_(b: Body) -> bool { return b.edges.x == 0 && b.edges.y > 0 && b.rings == 0; }
fn throughBody(p: vec3f, d: vec3f, m: u32, end: f32) -> Hit {
  var out = Hit(end, 9u, vec3f(0), p);
  if (m == VOID) {
    out = seek(p, d, end);
    if (out.into == 9u) { return out; } let kind = u32(body[inside_].kind); out.into = select(HARD, DARK, heaps_(body[inside_]) || pours_(body[inside_]) || eye.kinds[kind].w > 0); if (out.into == HARD) { core = kind; }
  } else {
    // Блоки одного целого тела стоят вплотную, и границы между ними нет: луч переходит из одного в другой.
    var w = along_(body[inside_], p, d); for (var k = 0; k < THROUGH && w.out < end && body[inside_].planes.y > 0; k++) { let next = seams[w.gate]; if (next == 0) { break; } inside_ = next - 1; let was = w; w = along_(body[inside_], p, d); if (w.in_ > w.out || w.out < was.out) { w = was; break; } }
    let long = clamp(w.out, 0f, end); let mist = eye.mists[core / 4u][core % 4u];
    if (mist > 0) { for (var k = 0; k < PARTS; k++) { scatter(mist, long / f32(PARTS), p + d * long * (f32(k) + 0.5) / f32(PARTS), d, eye.kinds[core].rgb, 1f, true); } }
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
  var own = rests[inside_].xyz + back(b.turn, x - b.at); let foot = footOf(length(x - eye.at)); var relief = n; if (pours_(b)) { let y = b.speed.y - (x.y - b.at.y); own.y = (sqrt(b.spin.y * b.spin.y + 2 * b.spin.z * y) - b.spin.y) / b.spin.z - b.round; } if (heaps_(b) || pours_(b)) { relief = bumpy(which, n, own, foot); }
  return Face(vec4f(grainOf(which, plain.rgb, own, foot), plain.w), b.grips, relief);
}
