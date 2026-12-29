// Чем заполнен мир для луча. Бруски и пол – точно, вещество – из сеток физики.
struct Bar { low: vec4f, high: vec4f, tint: vec4f, eats: vec4f } // w: преломление стекла; шероховатость, если металл; –; номер рисунка
@group(0) @binding(1) var<storage, read> bars: array<Bar>;
@group(0) @binding(2) var skin: texture_3d<f32>;
@group(0) @binding(3) var crust: texture_3d<f32>;
@group(0) @binding(4) var haze: texture_3d<f32>;
@group(0) @binding(5) var soft: sampler;
@group(0) @binding(14) var hollow: texture_3d<f32>; // пустые блоки, см. hollow
@group(0) @binding(10) var plane: texture_3d<f32>;
override firm: bool = true; // бывает ли в этой сцене твёрдое
const BLOCK = 4;
const VOID = 0u; const FLOWS = 1u; const HARD = 2u; const DARK = 3u; // твёрдое прозрачное и непрозрачное
fn grains(x: vec3f) -> vec4f { return textureSampleLevel(crust, soft, x / (eye.cells * eye.size), 0); }
// Две близкие поверхности жидкости сливаются в одну, без щели между ними (сглаженный максимум, Quilez).
fn joined(a: f32, b: f32) -> f32 { let h = max(1 - abs(a - b), 0f); return max(a, b) + h * h * 0.25; }
// Насколько точка внутри твёрдого, w, и куда смотрит его поверхность, xyz. Каждый узел рядом помнит свою грань, и мы меряем до самих граней, а не между узлами:
// у острых верна ближайшая – так сходятся рёбра, сглаженные усредняются – так получается круглое.
fn stone(x: vec3f) -> vec4f {
  let n = vec3i(textureDimensions(plane)); let g = x / (eye.cells * eye.size) * vec3f(n) - 0.5; let b = floor(g); let f = g - b; var sharp = vec4f(0, 0, 0, 9); var round = vec4f(0); var all = 0f;
  for (var k = 0; k < 8; k++) {
    let o = vec3f(f32(k & 1), f32((k >> 1) & 1), f32(k >> 2)); let q = textureLoad(plane, clamp(vec3i(b + o), vec3i(0), n - 1), 0); let l = dot(q.xyz, q.xyz); if (l == 0) { continue; }
    let to = f - o; if (l > 0.5) { let in_ = q.w - dot(q.xyz, to); if (in_ < sharp.w) { sharp = vec4f(q.xyz, in_); } }
    else { let w3 = mix(1 - f, f, o); let w = w3.x * w3.y * w3.z; all += w; round += w * vec4f(2 * q.xyz, q.w - 2 * dot(q.xyz, to)); }
  }
  if (all > 0) { round /= all; if (round.w < sharp.w) { return round; } } return sharp;
}
fn solidly(sure: f32, x: vec3f) -> f32 {  if (!firm || sure <= 0) { return sure; } return min(sure, stone(x).w); }
// Больше нуля – внутри: x – жидкости, y – твёрдого.
fn within(x: vec3f) -> vec2f {
  let s = textureSampleLevel(skin, soft, x / (eye.cells * eye.size), 0); let big = s.x - 0.5001;
  // Почти полная клетка пустот не имеет: щели между застывшими частицами заполнены жидким.
  let g = grains(x); return vec2f(max(joined(min(big, 0.5 - s.z), g.y), s.x - 0.75), solidly(g.x, x));
}
// Насколько непрозрачно твёрдое в этой точке, доля, и какого непрозрачного там больше: сталь подо льдом видна сквозь лёд. Номера веществ не усредняются, поэтому узлы читаем по одному.
fn darkAt(x: vec3f) -> vec2f {
  let n = vec3i(textureDimensions(crust)); let g = x / (eye.cells * eye.size) * vec3f(n) - 0.5; let b = floor(g); let f = g - b; var sum = 0f; var all = 0f; var most = vec2f(0);
  for (var k = 0; k < 8; k++) {
    let o = vec3i(k & 1, (k >> 1) & 1, k >> 2); let q = textureLoad(crust, clamp(vec3i(b) + o, vec3i(0), n - 1), 0); if (q.x <= -1) { continue; }
    let w3 = mix(1 - f, f, vec3f(o)); let w = w3.x * w3.y * w3.z; all += w; if (eye.kinds[u32(q.z)].w > 0) { sum += w; if (w > most.x) { most = vec2f(w, q.z); } }
  }
  return vec2f(sum / max(all, 1e-6), most.y);
}
// near – откуда смотрим: снаружи твёрдого достаточно знать, что оно началось, а какое – спросить один раз, на самой границе.
fn what(x: vec3f, near: u32) -> u32 { return kindOf(x, within(x), near); }
fn kindOf(x: vec3f, w: vec2f, near: u32) -> u32 { if (w.y > 0) { if (near >= HARD && eye.dark > 0 && darkAt(x).x > 0.5) { return DARK; } return HARD; } return select(VOID, FLOWS, w.x > 0); }
// Прозрачное твёрдое, в котором сейчас луч: лёд и стекло гасят и гнут свет каждый по-своему.
var<private> core: u32;
fn madeOf(x: vec3f) -> u32 { let n = vec3f(textureDimensions(crust)); return u32(textureLoad(crust, vec3i(clamp(x / (eye.cells * eye.size) * n, vec3f(0), n - 1)), 0).z); }
fn bending(m: u32) -> f32 { return select(select(1f, eye.tint.w, m == FLOWS), eye.clears[core].w, m == HARD); }
// Какой оно температуры.
fn warmOf(x: vec3f) -> f32 { let n = vec3f(textureDimensions(crust)); return textureLoad(crust, vec3i(clamp(x / (eye.cells * eye.size) * n, vec3f(0), n - 1)), 0).w; }

// Где луч входит в брусок и где выходит; y < x – мимо.
fn span(low: vec3f, high: vec3f, p: vec3f, d: vec3f) -> vec2f { let a = (low - p) / d; let b = (high - p) / d; let l = min(a, b); let h = max(a, b); return vec2f(max(l.x, max(l.y, l.z)), min(h.x, min(h.y, h.z))); }
fn faceOf(low: vec3f, high: vec3f, x: vec3f) -> vec3f { let q = (2 * x - low - high) / (high - low); let a = abs(q); return select(select(vec3f(0, 0, sign(q.z)), vec3f(0, sign(q.y), 0), a.y > a.z), vec3f(sign(q.x), 0, 0), a.x > max(a.y, a.z)); }
struct Stop { t: f32, n: vec3f, which: i32 } // which: -2 – ничего, -1 – пол, дальше номер бруска
fn stops(p: vec3f, d: vec3f) -> Stop {
  var s = Stop(1e9, vec3f(0, 1, 0), -2);
  if (d.y < 0 && p.y > eye.low) { let t = (eye.low - p.y) / d.y; let at = abs(p.xz + d.xz * t - eye.middle.xz); if (max(at.x, at.y) < eye.wide_) { s.t = t; s.which = -1; } }
  for (var i = 0; i < i32(eye.solids); i++) { let q = span(bars[i].low.xyz, bars[i].high.xyz, p, d); if (q.x < q.y && q.x > -1e-4 && q.x < s.t) { s.t = max(q.x, 0f); s.which = i; } }
  if (s.which >= 0) { s.n = faceOf(bars[s.which].low.xyz, bars[s.which].high.xyz, p + d * s.t); }
  return s;
}

// Свет, который несёт луч: что от него осталось и что он набрал по дороге (набирает только глаз).
var<private> left: vec3f; var<private> got: vec3f; var<private> gathers: bool;
struct Hit { t: f32, into: u32, n: vec3f, x: vec3f }
// Луч мог задеть угол твёрдого между двумя пробами a и b, обе снаружи. Внутри угла глубина вдоль луча сначала растёт, потом убывает: ищем, где она больше всего.
// one и two – глубина в них, меньше нуля.
fn corner(p: vec3f, d: vec3f, a: f32, b: f32, one: f32, two: f32) -> f32 {
  let nodes = f32(textureDimensions(crust).x) / (eye.cells.x * eye.size);
  if (-one - two > (b - a) * nodes) { return -1f; } // так быстро глубина не растёт: до твёрдого не достать
  var lo = a; var hi = b; for (var k = 0; k < 7; k++) { let c = mix(lo, hi, 0.38); let e = mix(lo, hi, 0.62); let u = within(p + d * c).y; if (u > 0) { return c; } if (u > within(p + d * e).y) { hi = e; } else { lo = c; } }
  let t = 0.5 * (lo + hi); return select(-1f, t, within(p + d * t).y > 0);
}
// Идёт внутри вещества m до границы с другим или до end. Клетка за клеткой: в стенке вещества нет, и граница с ней точная.
fn through(p: vec3f, d: vec3f, m: u32, end: f32) -> Hit {
  var out = Hit(end, 9u, vec3f(0), p); let block = eye.cells * eye.size; let a = -p / d; let b = (block - p) / d; let lo = min(a, b); let hi = max(a, b);
  var t = max(max(lo.x, max(lo.y, lo.z)), 0f); let last = min(end, min(hi.x, min(hi.y, hi.z))); if (t >= last) { return out; }
  var c = clamp(vec3i(floor((p + d * (t + 0.0001 * eye.size)) / eye.size)), vec3i(0), vec3i(eye.cells) - 1); let go = vec3i(sign(d)); let ahead = vec3f(max(go, vec3i(0)));
  var axis = select(select(2u, 1u, lo.y > lo.z), 0u, lo.x > max(lo.y, lo.z)); var fresh = t == 0; var hit = 1e9; var flat = false; var into = m;
  for (var k = 0; k < 256 && t < last; k++) {
    // Блок пуст – сразу на его дальнюю грань.
    if (m == VOID && textureLoad(hollow, c / BLOCK, 0).x > 0.5) {
      let low = c / BLOCK * BLOCK; let gate = (vec3f(low) + ahead * f32(BLOCK)) * eye.size; let far = (gate - p) / d; axis = select(select(2u, 1u, far.y < far.z), 0u, far.x < min(far.y, far.z));
      t = max(far[axis], t); c = clamp(vec3i(floor((p + d * t) / eye.size)), low, low + BLOCK - 1); c[axis] = select(low[axis] - 1, low[axis] + BLOCK, go[axis] > 0); fresh = true;
      if (any(c < vec3i(0)) || any(c >= vec3i(eye.cells))) { break; } continue;
    }
    let gate = ((vec3f(c) + ahead) * eye.size - p) / d; let next = select(select(2u, 1u, gate.y < gate.z), 0u, gate.x < min(gate.y, gate.z)); let leave = clamp(gate[next], t, last);
    let here = textureLoad(skin, c, 0);
    if (here.y > 0.5) { if (m != VOID) { hit = t; flat = true; into = VOID; break; } }
    else if ((here.w == 1 && m == VOID) || (here.w == 2 && m == FLOWS) || (here.w == 3 && m == HARD && (eye.dark == 0 || darkAt((vec3f(c) + 0.5) * eye.size).x == 0))) { fresh = true; }
    else {
      // На входе в клетку из стенки или снаружи – граница по грани клетки.
      if (m == VOID && !fresh) { let w = what(p + d * t, HARD); if (w != VOID) { hit = t; flat = true; into = w; break; } }
      let half = 0.5 * (leave - t); var prior = -9f;
      for (var part = 0; part < 2 && hit > 1e8; part++) {
        let from_ = t + half * f32(part); var far = from_ + half; let deep = within(p + d * far); var w = kindOf(p + d * far, deep, m);
        // Свету хватает и проб, а глазу край нужен ровный.
        if (firm && gathers && w == m && m < HARD && here.z > 0) { if (prior < -8) { prior = within(p + d * from_).y; } let edge = corner(p, d, from_, far, prior, deep.y); if (edge > 0) { far = edge; w = HARD; } prior = deep.y; }
        if (w != m) {
          var dry = from_; var wet = far;
          // В твёрдое входим сквозь плоскую грань: там глубина растёт ровно, и границу находит подобие треугольников (метод хорд, вариант «Иллинойс»).
          let bare_ = firm && m < HARD && w >= HARD && (deep.x > 0) == (m == FLOWS); var one = prior; var two = deep.y; if (bare_) { if (one < -8) { one = within(p + d * dry).y; } if (two <= 0) { two = within(p + d * wet).y; } }
          for (var s = 0; s < 6 && bare_ && one < 0 && two > 0; s++) { let mid = mix(dry, wet, -one / (two - one)); let v = within(p + d * mid).y; if (v > 0) { wet = mid; two = v; one *= 0.5; } else { dry = mid; one = v; two *= 0.5; } }
          for (var s = 0; s < 8 && !bare_; s++) { let mid = 0.5 * (dry + wet); if (what(p + d * mid, m) == m) { dry = mid; } else { wet = mid; } }
          hit = wet; into = what(p + d * wet, HARD);
        }
      }
      fresh = true;
    }
    let long = min(hit, leave) - t; let x = p + d * (t + 0.5 * long);
    if (m == VOID && eye.foggy > 0) { let g = textureSampleLevel(haze, soft, x / block, 0); if (g.x > 0.01) { scatter(g.x, long, x, d, vec3f(1), g.y, false); } }
    if (m == HARD && eye.metal == 0) { scatter(eye.mists[core / 4u][core % 4u], long, x, d, eye.kinds[core].rgb, 1f, true); }
    if (hit < 1e8) { break; }
    if (here.y > 0.5) { fresh = false; }
    axis = next; t = leave; c[next] += go[next];
    if (any(c < vec3i(0)) || any(c >= vec3i(eye.cells))) { if (m != VOID && t < end - 1e-4) { hit = t; flat = true; into = VOID; } break; }
  }
  if (hit > 1e8) { return out; }
  out.t = hit; out.into = into; out.x = p + d * hit; var g = vec3f(0);
  if (flat) { g[axis] = -sign(d[axis]); }
  else {
    // Поверхность смотрит туда, где вещества меньше.
    let hard = m == HARD || into >= HARD; let buried = m == HARD && into == DARK; // buried – граница непрозрачного внутри прозрачного
    let h = eye.size * select(1f, 0.5, hard); let w = select(0u, 1u, hard);
    var own = vec4f(0); if (hard && !buried) { own = stone(out.x); }
    if (own.w < 9 && dot(own.xyz, own.xyz) > 0.01) { g = own.xyz; } else { for (var q = 0u; q < 3u; q++) { var e = vec3f(0); e[q] = h; if (buried) { g[q] = darkAt(out.x - e).x - darkAt(out.x + e).x; } else { g[q] = within(out.x - e)[w] - within(out.x + e)[w]; } } }
    g = normalize(g + vec3f(0, 1e-6, 0));
  }
  out.n = select(g, -g, dot(g, d) > 0); return out;
}
// Мутное на пути: рассеивает. Свету от источника капли почти не мешают идти вперёд, глаз видит то, что они бросили вбок.
fn scatter(per: f32, long: f32, x: vec3f, d: vec3f, tint: vec3f, lit_: f32, milk: bool) {
  if (!gathers) { left *= exp(-per * long * select(0.15, 0.3, milk)); return; }
  let s = toward(x); let sent = shone(eye.glow, eye.half / s.w, 1f) * lit_; let base = 0.5 * (eye.dome + eye.floor * eye.dome) / PI;
  var c = sent * mix(1 / (4 * PI), forward(dot(s.xyz, d), 0.8), 0.5) + base;
  if (milk) { c = 0.8 * tint * (sent * arrived(x) * 0.5 + eye.dome) / PI; }
  let stop = 1 - exp(-per * long); got += left * stop * c; left *= 1 - stop;
}
// Стёкла на отрезке пути: часть света отражают, часть гасят своей толщей. Гнуть путь плоскому листу нечем: он сдвигает его на доли толщины.
fn panes(p: vec3f, d: vec3f, end: f32) {
  for (var i = i32(eye.solids); i < i32(eye.boxes); i++) {
    let b = bars[i]; let q = span(b.low.xyz, b.high.xyz, p, d); if (q.x >= q.y || q.x < 0 || q.x >= end) { continue; }
    let x = p + d * q.x; let n = faceOf(b.low.xyz, b.high.xyz, x); let f = sheetThrows(max(-dot(n, d), 0f), b.low.w);
    if (gathers) { let r = reflect(d, n); got += left * f * glance(x, r); }
    left *= (1 - f) * exp(-b.eats.rgb * (min(q.y, end) - q.x));
  }
}
var<private> met: u32; // во что непрозрачное упёрся луч: DARK – твёрдое, иначе жидкий металл
struct End { x: vec3f, d: vec3f, n: vec3f, which: i32, first: f32 } // which: -3 – непрозрачное из частиц
// Путь луча до того, на чём он кончится. Гнётся и отражается на каждой границе; из двух путей идёт по тому, где света больше.
fn travel(from_: vec3f, dir: vec3f, bent: bool, turns: i32) -> End {
  var p = from_; var d = dir; var m = VOID; var first = 0f; var gone = 0f;
  for (var k = 0; k < turns; k++) {
    let wall = stops(p, d); let h = through(p, d, m, wall.t); let end = min(h.t, wall.t);
    if (m != VOID) { left *= exp(-select(eye.eats, eye.clears[core].rgb, m == HARD) * end); } else { panes(p, d, end); }
    gone += end;
    // Вещество лежит прямо на дне: воздуха между ними нет.
    if (h.into == 9u || wall.t - h.t < 0.001) { if (first == 0) { first = gone; } return End(select(p + d * wall.t, p, wall.which == -2), d, wall.n, wall.which, first); }
    if (first == 0) { first = gone; }
    let one = bending(m); if (h.into == HARD) { core = madeOf(h.x - h.n * 0.3 * eye.size * select(1f, -1f, dot(h.n, d) > 0)); }
    let two = bending(h.into); let dark = h.into != VOID && (eye.metal > 0 || h.into == DARK);
    if (dark) { met = h.into; return End(h.x, d, h.n, -3, first); }
    var go = d;
    if (bent) {
      let f = thrown(max(-dot(h.n, d), 0f), one, two); let back = reflect(d, h.n);
      if (f > 0.5) { left *= f; go = back; }
      else { if (gathers && k < 2) { got += left * f * glance(h.x + h.n * 0.001, back); } left *= 1 - f; go = refract(d, h.n, one / two); m = h.into; }
    } else { m = h.into; }
    let side = select(-1f, 1f, dot(go, h.n) > 0); p = h.x + h.n * side * 0.01 * eye.size; d = normalize(go);
  }
  let wall = stops(p, d); return End(select(p + d * wall.t, p, wall.which == -2), d, wall.n, wall.which, first);
}
