// Где касаются два тела. Ищем одну общую ось: ту, по которой они разошлись больше всего или зашли друг в друга меньше всего (Gregorius, 2013, по памяти).
// Осью бывает грань одного, грань другого или пара рёбер. По грани касаются площадкой: встречная грань, обрезанная сторонами этой.
override again = 0u;
const SAME = 0.1; // дальше этой доли тела касание уже другое
struct Side { b: Body, at: vec3f, who: u32 } // тело, где его середина относительно первого и какое оно по счёту
// Углы и грани обоих в общих осях: их спрашивают сотни раз, поворачиваем однажды.
var<private> spots: array<array<vec3f, 32>, 2>; var<private> walls: array<array<vec4f, 16>, 2>;
fn sideOf(b: Body, at: vec3f, who: u32) -> Side {
  for (var k = 0u; k < min(b.corners.y, 32u); k++) { spots[who][k] = at + turned(b.turn, shape[b.corners.x + k].xyz); }
  for (var k = 0u; k < min(b.planes.y, 16u); k++) { let p = shape[b.planes.x + k]; let n = turned(b.turn, p.xyz); walls[who][k] = vec4f(n, p.w + dot(n, at)); }
  return Side(b, at, who);
}
fn corner(s: Side, k: u32) -> vec3f { return spots[s.who][k]; }
// Толщина тела вдоль n.
fn thick(s: Side, n: vec3f) -> f32 { var low = 1e9; var high = -1e9; for (var k = 0u; k < s.b.corners.y; k++) { let d = dot(n, corner(s, k)); low = min(low, d); high = max(high, d); } return high - low + 2 * s.b.round; }
// Как легко толкнуть тело в точке at вдоль n, 1/кг.
fn yields(b: Body, at: vec3f, n: vec3f) -> f32 { return b.light + dot(n, cross(eased(b, cross(at, n)), at)); }
struct Wall { out: vec3f, far: f32 }
fn plane(s: Side, k: u32) -> Wall { let w = walls[s.who][k]; return Wall(w.xyz, w.w); }
fn least(s: Side, n: vec3f) -> f32 { var l = 1e9; for (var k = 0u; k < s.b.corners.y; k++) { l = min(l, dot(n, corner(s, k))); } return l; }
struct Face { gap: f32, k: u32 }
// С какой стороны первое тело уже касалось второго. Выйти с обратной нельзя: зажатый осколок иначе продавило бы сквозь тонкую стенку, а там вытолкнуло наружу.
var<private> came: vec3f;
fn behind(n: vec3f) -> bool { return dot(n, came) > 0.5; } // n – от первого ко второму
fn faceOf(s: Side, o: Side) -> Face { var f = Face(-1e9, 0u); for (var k = 0u; k < s.b.planes.y; k++) { let w = plane(s, k); if (behind(select(w.out, -w.out, s.who == 1u))) { continue; } let g = least(o, w.out) - w.far; if (g > f.gap) { f = Face(g, k); } } return f; }

var<private> ring: array<vec3f, 24>; var<private> count: u32;
fn clip(out: vec3f, far: f32) {
  var next: array<vec3f, 24>; var n = 0u;
  for (var k = 0u; k < count; k++) {
    let a = ring[k]; let b = ring[(k + 1u) % count]; let x = dot(out, a) - far; let y = dot(out, b) - far;
    if (x <= 0 && n < 24u) { next[n] = a; n++; } if ((x < 0 && y > 0) || (x > 0 && y < 0)) { if (n < 24u) { next[n] = mix(a, b, x / (x - y)); n++; } }
  }
  ring = next; count = n;
}
fn ringAt(s: Side, face: u32, k: u32) -> vec3f { let r = s.b.rings + face * 2u; return corner(s, links[links[r] + k % links[r + 1u]]); }
fn ringOf(s: Side, face: u32) -> u32 { return links[s.b.rings + face * 2u + 1u]; }

var<private> found: array<Touch, 4>; var<private> finds: u32;
// n – от первого тела ко второму; x и y – точки на первом и на втором относительно середины первого, без round.
fn put(a: Side, b: Side, n: vec3f, x: vec3f, y: vec3f, near: f32) {
  let gap = dot(n, y - x) - a.b.round - b.b.round; if (finds >= EACH || gap > near) { return; }
  found[finds] = Touch(-n, gap, back(a.b.turn, x), 0f, back(b.b.turn, y - b.at), a.b.grips * b.b.grips, vec3f(0), 0f, vec4f(0)); finds++;
}
// Площадка: из углов обрезанной грани берём четыре – глубокий, самый дальний от него и два по разные стороны от этой прямой. Больше опор не нужно.
fn patch_(s: Side, face: u32, o: Side, near: f32, first: bool) {
  let w = plane(s, face); var other = 0u; var most = 1e9; for (var k = 0u; k < o.b.planes.y; k++) { let d = dot(plane(o, k).out, w.out); if (d < most) { most = d; other = k; } }
  count = min(ringOf(o, other), 24u); for (var k = 0u; k < count; k++) { ring[k] = ringAt(o, other, k); }
  let sides = ringOf(s, face); for (var k = 0u; k < sides && count > 0; k++) { let p = ringAt(s, face, k); let q = ringAt(s, face, k + 1u); let out = normalize(cross(q - p, w.out)); clip(out, dot(out, p)); }
  if (count == 0) { return; }
  var pick = array<u32, 4>(0u, 0u, 0u, 0u); var best = 1e9; for (var k = 0u; k < count; k++) { best = min(best, dot(w.out, ring[k])); }
  // Из почти одинаково глубоких – всегда крайний в одну и ту же сторону: иначе опора прыгала бы с угла на угол от последнего знака.
  let aside = ringAt(s, face, 1u) - ringAt(s, face, 0u); var most_ = -1e9; for (var k = 0u; k < count; k++) { let d = dot(aside, ring[k]); if (dot(w.out, ring[k]) < best + EVEN * min(s.b.reach, o.b.reach) && d > most_) { most_ = d; pick[0] = k; } }
  best = -1; for (var k = 0u; k < count; k++) { let d = distance(ring[k], ring[pick[0]]); if (d > best) { best = d; pick[1] = k; } }
  let line = cross(w.out, ring[pick[1]] - ring[pick[0]]); var up = 0f; var down = 0f; pick[2] = pick[0]; pick[3] = pick[0];
  for (var k = 0u; k < count; k++) { let d = dot(line, ring[k] - ring[pick[0]]); if (d > up) { up = d; pick[2] = k; } if (d < down) { down = d; pick[3] = k; } }
  for (var i = 0u; i < 4u; i++) {
    var again = false; for (var j = 0u; j < i; j++) { again |= pick[j] == pick[i]; } if (again) { continue; }
    let y = ring[pick[i]]; let x = y - w.out * (dot(w.out, y) - w.far); if (first) { put(s, o, w.out, x, y, near); } else { put(o, s, -w.out, y, x, near); }
  }
}
// Ближайшие точки двух отрезков.
fn cross_(p: vec3f, d: vec3f, q: vec3f, e: vec3f) -> vec2f {
  let r = p - q; let a = dot(d, d); let b = dot(e, e); let f = dot(e, r); let c = dot(d, r); let g = dot(d, e); let det = a * b - g * g;
  var s = 0f; if (det > 1e-6 * a * b) { s = clamp((g * f - c * b) / det, 0f, 1f); } var t = (g * s + f) / b;
  if (t < 0) { t = 0; s = clamp(-c / a, 0f, 1f); } else if (t > 1) { t = 1; s = clamp((g - c) / a, 0f, 1f); } return vec2f(s, t);
}
// Ближайшая к точке p точка многогранника и куда от неё до p; внутри – ближайшая грань.
struct Near { at: vec3f, out: vec3f }
fn nearest(s: Side, p: vec3f) -> Near {
  var deep = -1e9; var in_ = Near(p, vec3f(0, 1, 0)); var far = 1e9; var on = in_;
  for (var k = 0u; k < s.b.planes.y; k++) {
    let w = plane(s, k); let g = dot(w.out, p) - w.far; if (g > deep) { deep = g; in_ = Near(p - w.out * g, w.out); } if (g <= 0 || g >= far) { continue; }
    let x = p - w.out * g; var inside = true; let n = ringOf(s, k); for (var j = 0u; j < n; j++) { let a = ringAt(s, k, j); let b = ringAt(s, k, j + 1u); if (dot(cross(b - a, w.out), x - a) > 0) { inside = false; break; } }
    if (inside) { far = g; on = Near(x, w.out); }
  }
  if (deep <= 0) { return in_; }
  for (var k = 0u; k < s.b.edges.y; k++) {
    let a = corner(s, links[s.b.edges.x + k * 2u]); let e = corner(s, links[s.b.edges.x + k * 2u + 1u]) - a; let x = a + e * clamp(dot(p - a, e) / dot(e, e), 0f, 1f); let l = distance(p, x);
    if (l < far && l > 1e-9) { far = l; on = Near(x, (p - x) / l); }
  }
  return on;
}
@compute @workgroup_size(16) fn main(@builtin(global_invocation_id) id: vec3u) {
  if (id.x >= many() || (again == 1 && atomicLoad(&crowd.broke) == 0)) { return; } var pair = pairs.list[id.x]; let a = sideOf(body[pair.a], vec3f(0), 0u); let b = sideOf(body[pair.b], body[pair.b].at - body[pair.a].at, 1u);
  let near = nearby(a.b, b.b); finds = 0u;
  let before = min(atomicLoad(&past.many), yard.room); var old = before; for (var k = 0u; k < before; k++) { if (past.list[k].a == pair.a && past.list[k].b == pair.b) { old = k; break; } }
  if (old < before && past.list[old].many > 0) { came = touched[old * EACH].way; }
  if (a.b.planes.y == 0 && b.b.planes.y == 0) { let l = length(b.at); let n = select(vec3f(0, 1, 0), b.at / l, l > 1e-9); put(a, b, n, vec3f(0), b.at, near); }
  else if (a.b.planes.y == 0) { let q = nearest(b, vec3f(0)); put(a, b, -q.out, vec3f(0), q.at, near); }
  else if (b.b.planes.y == 0) { let q = nearest(a, b.at); put(a, b, q.out, q.at, b.at, near); }
  else {
    let one = faceOf(a, b); let two = faceOf(b, a); var most = max(one.gap, two.gap);
    if (most <= near) {
      // Рёбра берём, только если они заметно лучше граней: площадка устойчивее точки.
      var best = most + EVEN * min(a.b.reach, b.b.reach); var x = vec3f(0); var y = vec3f(0); var n = vec3f(0);
      for (var i = 0u; i < a.b.edges.y; i++) {
        let p = corner(a, links[a.b.edges.x + i * 2u]); let d = corner(a, links[a.b.edges.x + i * 2u + 1u]) - p;
        for (var j = 0u; j < b.b.edges.y; j++) {
          let q = corner(b, links[b.b.edges.x + j * 2u]); let e = corner(b, links[b.b.edges.x + j * 2u + 1u]) - q; var out = cross(d, e); let l = length(out); if (l < 1e-3 * length(d) * length(e)) { continue; }
          out /= l; if (dot(out, p) < 0) { out = -out; } if (behind(out)) { continue; } let g = dot(out, q - p); if (g <= best) { continue; }
          // Годится, только если оба тела целиком по разные стороны от этой пары рёбер.
          if (-least(a, -out) > dot(out, p) + 1e-5 || least(b, out) < dot(out, q) - 1e-5) { continue; }
          let t = cross_(p, d, q, e); best = g; n = out; x = p + d * t.x; y = q + e * t.y;
        }
      }
      if (dot(n, n) > 0) { put(a, b, n, x, y, near); } else if (one.gap >= two.gap - EVEN * min(a.b.reach, b.b.reach)) { patch_(a, one.k, b, near, true); } else { patch_(b, two.k, a, near, false); }
    }
  }
  // Столкнутся ли до следующего поиска: скорость сближения в середине касания и сколько в ней энергии.
  var closing = 0f; var way = vec3f(0); var one = vec3f(0); var two = vec3f(0); var hits = 0f; var long = 0f; var lead = vec3f(0);
  for (var k = 0u; k < finds; k++) { let t = found[k]; let x = turned(a.b.turn, t.one) - t.way * a.b.round; let y = turned(b.b.turn, t.two) + t.way * b.b.round; let v = -dot(t.way, a.b.speed + cross(a.b.spin, x) - b.b.speed - cross(b.b.spin, y)); if (v > 0 && t.gap <= v * yard.ahead) { closing = max(closing, v); way = t.way; if (hits == 0) { lead = x; } long = max(long, distance(lead, x)); one += x; two += y; hits += 1; } }
  pair.blow = 0; var springs = 0f;
  if (closing > yard.tug * yard.ahead) { // медленнее – подпрыгнул бы меньше чем на один шаг: это покой
    one /= hits; two /= hits; let own = vec2f(yields(a.b, one, way), yields(b.b, two, way)); let light = own.x + own.y;
    let ra = a.b.round; let rb = b.b.round; let s = stuff[u32(a.b.kind) * 2u]; let o = stuff[u32(b.b.kind) * 2u]; let energy = closing * closing / (2 * light); let stiff = vec2f(s.x, o.x); let dents = vec2f(s.z, o.z);
    var hit = sharpBlow(energy, long, stiff, dents); if (max(ra, rb) > 0) { hit = roundBlow(energy, select(max(ra, rb), ra * rb / (ra + rb), min(ra, rb) > 0), stiff, dents); }
    // Прогиб считаем сверх того, что тело сдвинулось целиком: это уже учтено массой. Толстое и маленькое не дрожит, тонкая стенка забирает почти всё.
    pair.lasts = lastsOf(hit.force, closing, light); let bends = vec2f(sways(thick(a, way), stuff[u32(a.b.kind) * 2u + 1u].y, s.x), sways(thick(b, way), stuff[u32(b.b.kind) * 2u + 1u].y, o.x)) - pair.lasts * own;
    hit = quivered(hit, closing, max(bends.x, 0f) + max(bends.y, 0f)); pair.blow = hit.force; springs = hit.back;
  }
  pair.many = finds; pairs.list[id.x] = pair; atomicAdd(&crowd.jolt[pair.a * JOLT + 6u], i32(finds)); atomicAdd(&crowd.jolt[pair.b * JOLT + 6u], i32(finds));
  // Давнее касание начинает с прошлого толчка: иначе в стопке нажим каждый раз заново доходил бы донизу.
  var press = 0f; var given = 0u; // какие из прежних касаний уже отдали свой толчок: каждый – только одному, иначе нажим удваивался бы
  for (var k = 0u; k < finds; k++) {
    var t = found[k]; if (springs > 0) { t.back = max(springs * -dot(t.way, a.b.speed + cross(a.b.spin, turned(a.b.turn, t.one)) - b.b.speed - cross(b.b.spin, turned(b.b.turn, t.two))), 0f); if (t.back < yard.tug * yard.ahead) { t.back = 0; } }
    if (old < before && t.back == 0) {
      var far = SAME * min(a.b.reach, b.b.reach); var who = EACH; for (var j = 0u; j < past.list[old].many; j++) { if ((given & (1u << j)) != 0) { continue; } let w = touched[old * EACH + j]; let l = distance(w.one, t.one); if (l < far && dot(w.way, t.way) > 0.9) { far = l; who = j; } }
      if (who < EACH) { given |= 1u << who; let w = touched[old * EACH + who]; t.load = w.load; t.press = w.press; t.hold = w.hold - t.way * dot(w.hold, t.way); }
    }
    touch[id.x * EACH + k] = t; press += max(length(t.press), pair.blow / f32(finds));
  }
  let heavy = i32(min(ceil(press), 1e7)); atomicAdd(&crowd.jolt[pair.a * JOLT + 7u], heavy); atomicAdd(&crowd.jolt[pair.b * JOLT + 7u], heavy);
}
