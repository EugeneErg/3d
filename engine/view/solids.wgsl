// Мир из твёрдых тел: луч встречает их форму точно, без сеток.
@group(0) @binding(2) var<storage, read> body: array<Body>;
@group(0) @binding(3) var<storage, read> shape: array<vec4f>;
var<private> inside_: u32; // в каком теле луч, когда он в твёрдом, и какое встретил последним
struct Way { in_: f32, out: f32, enters: vec3f, leaves: vec3f }
// Где прямая входит в тело и где выходит, и какими гранями; in_ > out – мимо.
fn along_(b: Body, p: vec3f, d: vec3f) -> Way {
  var w = Way(-1e9, 1e9, vec3f(0), vec3f(0)); let o = p - b.at; let t = -dot(o, d); let far = dot(o, o) - t * t; if (far > b.reach * b.reach) { w.in_ = 2e9; return w; }
  if (b.planes.y == 0) { let h = sqrt(b.round * b.round - far); w.in_ = t - h; w.out = t + h; w.enters = (o + d * w.in_) / b.round; w.leaves = (o + d * w.out) / b.round; return w; }
  let q = back(b.turn, o); let e = back(b.turn, d);
  for (var k = 0u; k < b.planes.y; k++) {
    let s = shape[b.planes.x + k]; let deep = dot(s.xyz, q) - s.w; let slope = dot(s.xyz, e); if (abs(slope) < 1e-7) { if (deep > 0) { w.in_ = 2e9; return w; } continue; }
    let x = -deep / slope; if (slope < 0) { if (x > w.in_) { w.in_ = x; w.enters = s.xyz; } } else if (x < w.out) { w.out = x; w.leaves = s.xyz; }
  }
  w.enters = turned(b.turn, w.enters); w.leaves = turned(b.turn, w.leaves); return w;
}
fn through(p: vec3f, d: vec3f, m: u32, end: f32) -> Hit {
  var out = Hit(end, 9u, vec3f(0), p);
  if (m == VOID) {
    for (var k = 0u; k < u32(eye.things); k++) { let b = body[k]; if (b.alive == 0 || b.light == 0) { continue; } let w = along_(b, p, d); if (w.in_ < w.out && w.in_ >= 0 && w.in_ < out.t) { out.t = w.in_; out.n = w.enters; inside_ = k; out.into = HARD; } }
    if (out.into == 9u) { return out; } let kind = u32(body[inside_].kind); out.into = select(HARD, DARK, eye.kinds[kind].w > 0); if (out.into == HARD) { core = kind; }
  } else {
    let w = along_(body[inside_], p, d); let long = clamp(w.out, 0f, end); let mist = eye.mists[core / 4u][core % 4u];
    if (mist > 0) { for (var k = 0; k < PARTS; k++) { scatter(mist, long / f32(PARTS), p + d * long * (f32(k) + 0.5) / f32(PARTS), d, eye.kinds[core].rgb, 1f, true); } }
    if (w.out >= end) { return out; } out.t = max(w.out, 0f); out.n = -w.leaves; out.into = VOID;
  }
  out.x = p + d * out.t; return out;
}
const PARTS = 4; // на столько отрезков делим путь в мутном: свет вдоль него разный
// Каким глаз видит непрозрачное в точке x. Место в самом теле известно, поэтому рисунок едет и вертится вместе с ним.
fn faceAt(x: vec3f, n: vec3f) -> Face {
  let b = body[inside_]; let kind = u32(b.kind); let plain = eye.kinds[kind]; let which = u32(eye.drawn[kind / 4u][kind % 4u]);
  return Face(vec4f(grainOf(which, plain.rgb, back(b.turn, x - b.at), footOf(length(x - eye.at))), plain.w), 0f);
}
