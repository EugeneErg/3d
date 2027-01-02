// Путь луча: один для глаза и для света. Из чего сложен мир, он не знает – спрашивает through (grid или solids).
struct Bar { low: vec4f, high: vec4f, tint: vec4f, eats: vec4f } // w: преломление стекла; шероховатость, если металл; –; номер рисунка
@group(0) @binding(1) var<storage, read> bars: array<Bar>;
const VOID = 0u; const FLOWS = 1u; const HARD = 2u; const DARK = 3u; // твёрдое прозрачное и непрозрачное
// Прозрачное твёрдое, в котором сейчас луч: лёд и стекло гасят и гнут свет каждый по-своему.
var<private> core: u32;
// Жидкость, которой луч идёт: сколько света в ней уже погасло, доля в степени e, и как она преломляет. Если жидкостей в сцене несколько, узнаём по дороге.
var<private> drunk: vec3f; var<private> clouded: vec3f; var<private> stream: f32;
fn bending(m: u32) -> f32 { return select(select(1f, select(eye.tint.w, stream, eye.brews > 0), m == FLOWS), eye.clears[core].w, m == HARD); }
// Где луч входит в брусок и где выходит; y < x – мимо. turn – единица на направление: делим один раз на луч, а не на каждый брусок.
fn span(low: vec3f, high: vec3f, p: vec3f, turn: vec3f) -> vec2f { let a = (low - p) * turn; let b = (high - p) * turn; let l = min(a, b); let h = max(a, b); return vec2f(max(l.x, max(l.y, l.z)), min(h.x, min(h.y, h.z))); }
fn faceOf(low: vec3f, high: vec3f, x: vec3f) -> vec3f { let q = (2 * x - low - high) / (high - low); let a = abs(q); return select(select(vec3f(0, 0, sign(q.z)), vec3f(0, sign(q.y), 0), a.y > a.z), vec3f(sign(q.x), 0, 0), a.x > max(a.y, a.z)); }
// Задевает ли луч сосуд вообще: последним в списке лежит брусок, в который входят все. Мимо него незачем спрашивать каждого.
fn nears(p: vec3f, turn: vec3f) -> bool { let all = bars[u32(eye.boxes)]; let q = span(all.low.xyz, all.high.xyz, p, turn); return q.x < q.y && q.y > -0.001; }
struct Stop { t: f32, n: vec3f, which: i32 } // which: -2 – ничего, -1 – пол, дальше номер бруска
fn stops(p: vec3f, d: vec3f) -> Stop {
  var s = Stop(1e9, vec3f(0, 1, 0), -2);
  if (d.y < 0 && p.y > eye.low) { let t = (eye.low - p.y) / d.y; let at = abs(p.xz + d.xz * t - eye.middle.xz); if (max(at.x, at.y) < eye.wide_) { s.t = t; s.which = -1; } }
  let turn = 1 / d; if (!nears(p, turn)) { return s; }
  for (var i = 0; i < i32(eye.solids); i++) { let q = span(bars[i].low.xyz, bars[i].high.xyz, p, turn); if (q.x < q.y && q.x > -1e-4 && q.x < s.t) { s.t = max(q.x, 0f); s.which = i; } }
  if (s.which >= 0) { s.n = faceOf(bars[s.which].low.xyz, bars[s.which].high.xyz, p + d * s.t); }
  return s;
}

// Свет, который несёт луч: что от него осталось и что он набрал по дороге (набирает только глаз).
struct Hit { t: f32, into: u32, n: vec3f, x: vec3f } // into: 9 – ничего не встретил; n – навстречу лучу
var<private> left: vec3f; var<private> got: vec3f; var<private> gathers: bool;
// Мутное на пути: рассеивает. Свету от источника капли почти не мешают идти вперёд, глаз видит то, что они бросили вбок.
fn scatter(per: f32, long: f32, x: vec3f, d: vec3f, tint: vec3f, lit_: f32, kind: vec2f, milk: bool) { // kind: насколько шлёт вперёд; что пропадает для света, идущего насквозь
  if (!gathers) { left *= exp(-per * long * kind.y); return; }
  let s = toward(x); let sent = shone(eye.glow, eye.half / s.w, 1f) * lit_; let base = 0.5 * (eye.dome + eye.floor * eye.dome) / PI;
  var c = tint * (sent * mix(1 / (4 * PI), forward(dot(s.xyz, d), kind.x), 0.5) + base);
  if (milk) { c = tint * (sent * arrived(x) * 0.5 + eye.dome) / PI; }
  let stop = 1 - exp(-per * long); got += left * stop * c; left *= 1 - stop;
}
// Стёкла на отрезке пути: часть света отражают, часть гасят своей толщей. Гнуть путь плоскому листу нечем: он сдвигает его на доли толщины.
fn panes(p: vec3f, d: vec3f, end: f32) {
  let turn = 1 / d; if (!nears(p, turn)) { return; }
  for (var i = i32(eye.solids); i < i32(eye.boxes); i++) {
    let b = bars[i]; let q = span(b.low.xyz, b.high.xyz, p, turn); if (q.x >= q.y || q.x < 0 || q.x >= end) { continue; }
    let x = p + d * q.x; let n = faceOf(b.low.xyz, b.high.xyz, x); let f = sheetThrows(max(-dot(n, d), 0f), b.low.w);
    if (gathers) { let r = reflect(d, n); got += left * f * glance(x, r); }
    left *= (1 - f) * exp(-b.eats.rgb * (min(q.y, end) - q.x));
    let back_ = d * (min(q.y, end) - q.x); for (var side = 0; side < 2; side++) { let y = x + back_ * f32(side); let m = faceOf(b.low.xyz, b.high.xyz, y); let rest = dusty(y, m); if (rest.w > 0.003) { if (gathers) { got += left * rest.w * rest.rgb * light(y, select(m, -m, dot(m, d) > 0)) / PI; } left *= 1 - rest.w; } }
  }
}
struct Face { tint: vec4f, warm: f32, n: vec3f } // цвет и w – как в eye.kinds; температура, К; куда смотрит само зерно
var<private> met: u32; // во что непрозрачное упёрся луч: DARK – твёрдое, иначе жидкий металл
struct End { x: vec3f, d: vec3f, n: vec3f, which: i32, first: f32 } // which: -3 – непрозрачное вещество
// Путь луча до того, на чём он кончится. Гнётся и отражается на каждой границе; из двух путей идёт по тому, где света больше.
fn travel(from_: vec3f, dir: vec3f, bent: bool, turns: i32) -> End {
  var p = from_; var d = dir; var m = VOID; var first = 0f; var gone = 0f;
  for (var k = 0; k < turns; k++) {
    drunk = vec3f(0); clouded = vec3f(0); let wall = stops(p, d); let h = through(p, d, m, wall.t); let end = min(h.t, wall.t);
    // Свет источника в мутном: часть прошла прямо, часть просочилась.
    if (any(clouded > vec3f(0))) { left *= exp(-drunk - clouded) + (1 - exp(-clouded)) * seeps(drunk, clouded); }
    else if (m != VOID) { left *= exp(-select(select(eye.eats * end, drunk, eye.brews > 0), eye.clears[core].rgb * end, m == HARD)); } else { panes(p, d, end); }
    gone += end;
    // Вещество лежит прямо на дне: воздуха между ними нет.
    if (h.into == 9u || wall.t - h.t < 0.001) { if (first == 0) { first = gone; } return End(select(p + d * wall.t, p, wall.which == -2), d, wall.n, wall.which, first); }
    if (first == 0) { first = gone; }
    let one = bending(m);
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
