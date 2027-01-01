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
  if (b.planes.y == 0) { let h = sqrt(b.round * b.round - far); w.in_ = t - h; w.out = t + h; w.enters = (o + d * w.in_) / b.round; w.leaves = (o + d * w.out) / b.round; return w; }
  let q = back(b.turn, o); let e = back(b.turn, d);
  for (var k = 0u; k < b.planes.y; k++) {
    let s = shape[b.planes.x + k]; let deep = dot(s.xyz, q) - s.w; let slope = dot(s.xyz, e); if (abs(slope) < 1e-7) { if (deep > 0) { w.in_ = 2e9; return w; } continue; }
    let x = -deep / slope; if (slope < 0) { if (x > w.in_) { w.in_ = x; w.enters = s.xyz; } } else if (x < w.out) { w.out = x; w.leaves = s.xyz; w.gate = b.planes.x + k; }
  }
  w.enters = turned(b.turn, w.enters); w.leaves = turned(b.turn, w.leaves); return w;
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
fn throughBody(p: vec3f, d: vec3f, m: u32, end: f32) -> Hit {
  var out = Hit(end, 9u, vec3f(0), p);
  if (m == VOID) {
    out = seek(p, d, end);
    if (out.into == 9u) { return out; } let kind = u32(body[inside_].kind); out.into = select(HARD, DARK, eye.kinds[kind].w > 0); if (out.into == HARD) { core = kind; }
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
// Каким глаз видит непрозрачное в точке x. Место в самом теле известно, поэтому рисунок едет и вертится вместе с ним.
fn faceOfBody(x: vec3f, n: vec3f) -> Face {
  let b = body[inside_]; let kind = u32(b.kind); let plain = eye.kinds[kind]; let which = u32(eye.drawn[kind / 4u][kind % 4u]);
  return Face(vec4f(grainOf(which, plain.rgb, rests[inside_].xyz + back(b.turn, x - b.at), footOf(length(x - eye.at))), plain.w), 0f);
}
