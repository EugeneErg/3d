// Жидкость на сетке физики: большая вода и тонкая, струи и плёнки.
@group(0) @binding(2) var skin: texture_3d<f32>;
@group(0) @binding(3) var crust: texture_3d<f32>;
@group(0) @binding(4) var haze: texture_3d<f32>;
@group(0) @binding(5) var soft: sampler;
@group(0) @binding(14) var hollow: texture_3d<f32>; // однородные блоки, см. hollow
@group(0) @binding(18) var brew: texture_3d<f32>; // что гасит жидкость и как гнёт, см. brew
@group(0) @binding(21) var twine: texture_3d<f32>; // сплошные струи: до оси и радиус, клеток, см. twine
const BLOCK = 4;
var<private> threads: bool; // проходит ли здесь струя
// До оси – вектор, и между клетками он меняется ровно, как и сама ось: нить выходит гладкой, хоть бы и в сто раз тоньше клетки.
// Смешиваем сами: у видеокарты доля между клетками с шагом 1/256, и тонкая нить от этого зернится.
fn axisFrom(x: vec3f) -> vec4f {
  let g = x / eye.size - 0.5; let b = floor(g); let f = g - b; let top = vec3i(eye.cells) - 1; var s = vec4f(0);
  for (var k = 0; k < 8; k++) { let o = vec3i(k & 1, (k >> 1) & 1, k >> 2); let w = mix(1 - f, f, vec3f(o)); s += w.x * w.y * w.z * textureLoad(twine, clamp(vec3i(b) + o, vec3i(0), top), 0); }
  return s;
}
// Где луч входит в нить между from_ и to, м; меньше нуля – мимо. Ищем точку, ближайшую к оси: нить тоньше клетки шагами не поймать, – а край уточняем по самой нити делением пополам.
fn inside(s: vec4f) -> bool { return s.w > 0 && dot(s.xyz, s.xyz) < s.w * s.w; }
fn enters(p: vec3f, d: vec3f, from_: f32, to: f32) -> f32 {
  let half = 0.5 * (to - from_); var a = axisFrom(p + d * from_);
  for (var part = 0; part < 2; part++) {
    let start = from_ + half * f32(part); if (inside(a)) { return start; } let b = axisFrom(p + d * (start + half)); let e = b - a;
    var wet = start + half * clamp((a.w * e.w - dot(a.xyz, e.xyz)) / max(dot(e.xyz, e.xyz) - e.w * e.w, 1e-9), 0f, 1f);
    if (!inside(axisFrom(p + d * wet))) { wet = select(-1f, start + half, inside(b)); }
    if (wet >= 0) { var dry = start; for (var s = 0; s < 8; s++) { let mid = 0.5 * (dry + wet); if (inside(axisFrom(p + d * mid))) { wet = mid; } else { dry = mid; } } return wet; }
    a = b;
  }
  return -1f;
}
// Две близкие поверхности жидкости сливаются в одну, без щели между ними (сглаженный максимум, Quilez).
fn joined(a: f32, b: f32) -> f32 { let h = max(1 - abs(a - b), 0f); return max(a, b) + h * h * 0.25; }
var<private> plain: bool; // вокруг только большая вода и воздух: частицы ответа не изменят
// Насколько точка внутри жидкости; меньше нуля – снаружи.
fn within(x: vec3f) -> f32 {
  let q = x / (eye.cells * eye.size); let big = textureSampleLevel(skin, soft, q, 0).x - 0.5001; var in_ = big; if (!plain) { in_ = joined(big, textureSampleLevel(crust, soft, q, 0).x); }
  if (!threads) { return in_; } let s = axisFrom(x); return max(in_, s.w - length(s.xyz));
}
// Поверхность здесь – бок нити, а не воды вокруг.
fn spun(x: vec3f) -> bool { if (!threads) { return false; } let s = axisFrom(x); threads = false; let rest = within(x); threads = true; return s.w > 0 && s.w - length(s.xyz) >= rest; }
fn what(x: vec3f) -> u32 { return select(VOID, FLOWS, within(x) > 0); }
fn brewAt(x: vec3f) -> vec4f { return textureLoad(brew, clamp(vec3i(x / eye.size), vec3i(0), vec3i(eye.cells) - 1), 0); }
fn sip(m: u32, x: vec3f, long: f32) { if (m == FLOWS && eye.brews > 0) { drunk += brewAt(x).rgb * max(long, 0f); } }
fn gone(c: vec3i) -> bool { return any(c < vec3i(0)) || any(c >= vec3i(eye.cells)); }
// Идёт в воздухе или в воде (m) до границы между ними или до end. Клетка за клеткой: в стенке вещества нет, и граница с ней точная.
fn throughWater(p: vec3f, d: vec3f, m: u32, end: f32) -> Hit {
  var out = Hit(end, 9u, vec3f(0), p); let block = eye.cells * eye.size; let a = -p / d; let b = (block - p) / d; let lo = min(a, b); let hi = max(a, b);
  var t = max(max(lo.x, max(lo.y, lo.z)), 0f); let last = min(end, min(hi.x, min(hi.y, hi.z))); if (t >= last) { return out; }
  var c = clamp(vec3i(floor((p + d * (t + 0.0001 * eye.size)) / eye.size)), vec3i(0), vec3i(eye.cells) - 1); let go = vec3i(sign(d)); let ahead = vec3f(max(go, vec3i(0)));
  var axis = select(select(2u, 1u, lo.y > lo.z), 0u, lo.x > max(lo.y, lo.z)); var fresh = t == 0; var hit = 1e9; var flat = false; var into = m;
  for (var k = 0; k < 256 && t < last; k++) {
    // Блок весь пуст или весь из воды, в которой луч и идёт, – сразу на его дальнюю грань.
    if (textureLoad(hollow, c / BLOCK, 0).x == f32(m + 1u)) {
      let low = c / BLOCK * BLOCK; let gate = (vec3f(low) + ahead * f32(BLOCK)) * eye.size; let far = (gate - p) / d; axis = select(select(2u, 1u, far.y < far.z), 0u, far.x < min(far.y, far.z));
      let gate_ = max(far[axis], t); sip(m, p + d * 0.5 * (t + gate_), min(gate_, last) - t); t = gate_; c = clamp(vec3i(floor((p + d * t) / eye.size)), low, low + BLOCK - 1); c[axis] = select(low[axis] - 1, low[axis] + BLOCK, go[axis] > 0); fresh = true;
      if (gone(c)) { if (m != VOID && t < end - 1e-4) { hit = t; flat = true; into = VOID; } break; } continue;
    }
    let gate = ((vec3f(c) + ahead) * eye.size - p) / d; let next = select(select(2u, 1u, gate.y < gate.z), 0u, gate.x < min(gate.y, gate.z)); let leave = clamp(gate[next], t, last);
    let here = textureLoad(skin, c, 0); plain = here.w == 4; threads = here.z > 0;
    var spot = -1f; if (threads && m == VOID) { spot = enters(p, d, t, leave); } let upto = select(leave, spot, spot >= 0); // войдёт в нить – но прежде мог войти в лужу
    if (here.y > 0.5) { if (m != VOID) { hit = t; flat = true; into = VOID; break; } }
    else if ((here.w == 1 && m == VOID) || (here.w == 2 && m == FLOWS)) { fresh = true; }
    else {
      // На входе в клетку из стенки или снаружи – граница по грани клетки.
      if (m == VOID && !fresh && what(p + d * t) != VOID) { hit = t; flat = true; into = FLOWS; break; }
      let half = 0.5 * (upto - t);
      for (var part = 0; part < 2 && hit > 1e8; part++) {
        var dry = t + half * f32(part); var wet = dry + half; if (what(p + d * wet) == m) { continue; }
        for (var s = 0; s < 8; s++) { let mid = 0.5 * (dry + wet); if (what(p + d * mid) == m) { dry = mid; } else { wet = mid; } }
        hit = wet; into = select(FLOWS, VOID, m == FLOWS);
      }
      fresh = true;
    }
    if (spot >= 0 && hit > 1e8) { hit = spot; into = FLOWS; }
    let long = min(hit, leave) - t; let x = p + d * (t + 0.5 * long);
    sip(m, x, long);
    if (m == VOID && eye.foggy > 0) { let g = textureSampleLevel(haze, soft, x / block, 0); if (g.x > 0.01) { scatter(g.x, long, x, d, vec3f(1), g.y, false); } }
    if (hit < 1e8) { break; }
    if (here.y > 0.5) { fresh = false; }
    axis = next; t = leave; c[next] += go[next];
    if (gone(c)) { if (m != VOID && t < end - 1e-4) { hit = t; flat = true; into = VOID; } break; }
  }
  if (hit > 1e8) { plain = false; threads = false; return out; }
  out.t = hit; out.into = into; out.x = p + d * hit; var g = vec3f(0);
  // Поверхность смотрит туда, где вещества меньше.
  if (flat) { g[axis] = -sign(d[axis]); } else if (spun(out.x)) { g = -normalize(axisFrom(out.x).xyz); } else { threads = false; for (var q = 0u; q < 3u; q++) { var e = vec3f(0); e[q] = eye.size; g[q] = within(out.x - e) - within(out.x + e); } g = normalize(g + vec3f(0, 1e-6, 0)); }
  plain = false; threads = false;
  out.n = select(g, -g, dot(g, d) > 0); if (into == FLOWS && eye.brews > 0) { stream = brewAt(out.x - out.n * 0.3 * eye.size).w; } return out;
}
