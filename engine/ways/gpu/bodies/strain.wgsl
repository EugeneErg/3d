// Выдержит ли тело то, что на него сейчас давит. Звук успевает пробежать его за удар много раз, поэтому сила в каждом сечении – как в покое (Müller, 2001):
// половина тела едет вместе с целым, и чего ей для этого не хватает от касаний, то передаёт сечение (Umetani и Schmidt, 2013, по памяти).
// Трещина идёт поперёк наибольшего растяжения (Erdogan и Sih, 1963): в слабом сечении смотрим, куда тянет, и поворачиваем плоскость поперёк. См. docs/core-crack.md.
const SLICES = 9u; const LOADS = 32u; const SIDES = 6u;
var<private> me: Body; var<private> loads: u32; var<private> at: array<vec3f, LOADS>; var<private> by: array<vec3f, LOADS>;
var<private> pace: vec3f; var<private> spins: vec3f; var<private> dense: f32; var<private> stiff: f32; var<private> bulk: f32; // как едет целое, плотность, жёсткость, объём
var<private> even: mat3x3f; // среднее напряжение тела, Па
// Слабое место: самое сильное растяжение, где оно и поперёк чего; across – направление, вдоль которого тянет одинаково; squeeze – с какой силой половины сдавлены; joules – запас на метр толщины.
struct Weak { pulls: f32, plane: vec4f, spot: vec3f, across: vec3f, area: f32, squeeze: f32, joules: f32 }
// Главные оси тела: вдоль самой длинной его легче всего раскрутить.
fn spun(b: Body, v: vec3f) -> vec3f { return vec3f(b.ease.x * v.x + b.skew.x * v.y + b.skew.y * v.z, b.skew.x * v.x + b.ease.y * v.y + b.skew.z * v.z, b.skew.y * v.x + b.skew.z * v.y + b.ease.z * v.z); }
// Поиск начинаем с нормали одной из граней: у кубика все оси равны, и лежать им лучше вдоль него, чем наискось. off – поперёк чего искать, ноль – где угодно.
fn axisOf(b: Body, off: vec3f) -> vec3f {
  var v = aside(select(off, vec3f(1, 0, 0), dot(off, off) == 0)); var best = 0f;
  for (var f = 0u; f < b.planes.y; f++) { let n = shape[b.planes.x + f].xyz; let w = n - off * dot(off, n); let l = dot(w, w); if (l < 0.01) { continue; } let e = dot(w, spun(b, w)) / l; if (e > best * 1.001) { best = e; v = w / sqrt(l); } }
  for (var k = 0; k < 24; k++) { var w = spun(b, v); w -= off * dot(w, off); v = normalize(w); } return v;
}
fn spanOf(n: vec3f) -> vec2f { var s = vec2f(1e9, -1e9); for (var k = 0u; k < me.corners.y; k++) { let d = dot(n, shape[me.corners.x + k].xyz); s = vec2f(min(s.x, d), max(s.y, d)); } return s; }
// Напряжение в точке сечения: через само сечение передаётся through, Па, а вбок тело сжато так, как в среднем целое.
fn stateOf(n: vec3f, through: vec3f) -> mat3x3f { let off = through - even * n; let d = outer(off, n); return even + d + transpose(d) - dot(off, n) * outer(n, n); }
// Сечение тела плоскостью: что через него передаётся и где оно слабее всего. area = 0 – плоскость мимо или отрезает то, что мы не отделяем: силу в таком уголке по целому сечению не узнать.
fn sectionOf(plane: vec4f) -> Weak {
  var w = Weak(0f, plane, vec3f(0), vec3f(0), 0f, 0f, 0f); let n = plane.xyz; if (!slice(plane, 1f, 1e-5 * me.reach)) { return w; }
  let h = bulkOf(); if (min(h.volume, bulk - h.volume) < yard.crumb) { return w; }
  let c = piece.faces - 1u; let u = aside(n); let v = cross(n, u); let o = piece.ring[c][0]; var area = 0f; var mid = vec2f(0); var two = vec3f(0);
  for (var j = 1u; j + 1u < piece.size[c]; j++) {
    let x = piece.ring[c][j] - o; let y = piece.ring[c][j + 1u] - o; let p = vec2f(dot(x, u), dot(x, v)); let q = vec2f(dot(y, u), dot(y, v)); let t = (p.x * q.y - p.y * q.x) / 2; let m = p + q;
    area += t; mid += t * m / 3; two += t / 12 * (vec3f(m * m, m.x * m.y) + vec3f(p * p, p.x * p.y) + vec3f(q * q, q.x * q.y));
  }
  if (area <= 0) { return w; } mid /= area; let cut = Section(area, two.x - area * mid.x * mid.x, two.y - area * mid.y * mid.y, two.z - area * mid.x * mid.y); let heart = o + u * mid.x + v * mid.y;
  // Половине не хватает до её доли движения – это и передаёт сечение.
  let mass = h.volume * dense; let lazy = vec3f(h.spread.y + h.spread.z, h.spread.x + h.spread.z, h.spread.x + h.spread.y) * dense; let mixed = -h.skew * dense;
  let goes = mass * (pace + cross(spins, h.middle)); var pull = goes; var bend = cross(h.middle - heart, goes) + vec3f(lazy.x * spins.x + mixed.x * spins.y + mixed.y * spins.z, mixed.x * spins.x + lazy.y * spins.y + mixed.z * spins.z, mixed.y * spins.x + mixed.z * spins.y + lazy.z * spins.z);
  for (var j = 0u; j < loads; j++) { if (dot(n, at[j]) <= plane.w) { pull -= by[j]; bend -= cross(at[j] - heart, by[j]); } }
  let along = dot(pull, n); let aside_ = pull - n * along; let g = slope(cut, vec2f(dot(bend, u), dot(bend, v))); let twist = dot(bend, n) / (cut.xx + cut.yy);
  w.area = area; w.squeeze = max(-along, 0f); w.joules = joulesOf(cut, g, along, length(aside_), stiff);
  // Сдвиг двоякий: ровный от общего сжатия тела и от перекоса половин. Второму у края не за что тянуть, а в середине прямоугольного сечения он в полтора раза больше среднего (Журавский).
  let flat = even * n - n * dot(n, even * n); let tilts = 1.5 * (aside_ / area - flat);
  let middle = stretch(stateOf(n, n * along / area + flat + tilts), n); w.pulls = middle.w; w.spot = heart; w.plane = vec4f(middle.xyz, 0); w.across = select(u, normalize(cross(n, tilts)), dot(tilts, tilts) > 0);
  // На краю – изгиб и кручение.
  for (var j = 0u; j < piece.size[c]; j++) {
    let r = piece.ring[c][j] - heart; let edge = stretch(stateOf(n, n * (along / area + g.x * dot(r, u) + g.y * dot(r, v)) + flat + twist * cross(n, r)), n);
    if (edge.w > w.pulls) { w.pulls = edge.w; w.spot = piece.ring[c][j]; w.plane = vec4f(edge.xyz, 0); w.across = select(u, normalize(u * g.y - v * g.x), dot(g, g) > 0); }
  }
  w.plane.w = dot(w.plane.xyz, w.spot); return w;
}
// Все сечения поперёк n: самое слабое, запас всего тела и сжатие в среднем по толщине.
struct Sweep { worst: Weak, far: f32, joules: f32, squeeze: f32 }
fn sweep(n: vec3f) -> Sweep {
  let s = spanOf(n); let step = (s.y - s.x) / f32(SLICES + 1u); var all = Sweep();
  for (var k = 1u; k <= SLICES; k++) { let far = s.x + step * f32(k); let w = sectionOf(vec4f(n, far)); all.joules += w.joules * step; all.squeeze += w.squeeze / f32(SLICES); if (w.pulls > all.worst.pulls) { all.worst = w; all.far = far; } }
  return all;
}
// Куда пойдёт трещина: поперёк растяжения, а если так отломится лишь то, что мы не отделяем, – по самому сечению. Прочность повёрнутым сечением не мерим: у груза оно
// срезает уголок, где формула балки врёт (кубик под прессом рассыпался при двадцатой доле предела).
fn turnedOf(all: Sweep, n: vec3f) -> Weak {
  var w = all.worst; let real_ = sectionOf(w.plane); if (real_.area > 0) { w.area = real_.area; } else { w.plane = vec4f(n, all.far); }
  w.across = normalize(w.across - w.plane.xyz * dot(w.across, w.plane.xyz)); return w;
}
// Раскол через линию удара: сжатое между двумя местами тянет поперёк с силой 1,4·F/(2πa²), 2a – расстояние между ними (Hiramatsu и Oka, 1965). У неровного камня вместо 4a² – 4/π
// площади сечения через эту линию (так мерят прочность глыб, ISRM, 1985, по памяти). Широкая площадка распирает слабее: на долю её ширины от ширины тела (Mörsch, 1924, по памяти).
fn split_(way: vec3f, spot: vec3f, force: f32, patch_: vec2u) -> Weak {
  var best = Weak(); let u = aside(way); let v = cross(way, u);
  for (var k = 0u; k < SIDES; k++) {
    let a = PI * f32(k) / f32(SIDES); let n = u * cos(a) + v * sin(a); let plane = vec4f(n, dot(n, spot)); var w = sectionOf(plane); if (w.area <= 0) { continue; }
    var low = 1e9; var high = -1e9; for (var j = patch_.x; j < patch_.y; j++) { let d = dot(n, at[j]); low = min(low, d); high = max(high, d); } let s = spanOf(n);
    w.pulls = 0.7 * force / w.area * max(1 - (high - low) / (s.y - s.x), 0f); if (w.pulls > best.pulls) { best = w; best.plane = plane; best.spot = spot; best.across = way; }
  }
  return best;
}
// Среднее напряжение тела следует из сил на нём без всяких допущений (Love и Weber, по памяти): силы на свои плечи минус то, что ушло на разгон.
fn meanOf(h: Bulk) -> mat3x3f {
  let own = mat3x3f(vec3f(h.spread.x, h.skew.x, h.skew.y), vec3f(h.skew.x, h.spread.y, h.skew.z), vec3f(h.skew.y, h.skew.z, h.spread.z));
  var all = -dense * mat3x3f(cross(spins, vec3f(1, 0, 0)), cross(spins, vec3f(0, 1, 0)), cross(spins, vec3f(0, 0, 1))) * own;
  for (var j = 0u; j < loads; j++) { all += outer(by[j], at[j]); } return (all + transpose(all)) * (0.5 / h.volume);
}
@compute @workgroup_size(4) fn main(@builtin(global_invocation_id) id: vec3u) {
  if (id.x >= atomicLoad(&crowd.suspects)) { return; } let i = suspect[id.x]; me = body[i]; let b = me;
  var most = 0f; var way = vec3f(0); var spot = vec3f(0); var patch_ = vec2u(0); var tough = 1f; let tires = stuff[u32(b.kind) * 2u + 1u].z; var force = vec3f(0); var twist = vec3f(0); let n = many();
  for (var p = 0u; p < n; p++) {
    let pair = pairs.list[p]; if (pair.many == 0 || (pair.a != i && pair.b != i)) { continue; } let first = pair.a == i; let from_ = loads; var all = vec3f(0); var mid = vec3f(0); var sum = 0f; var hit = false;
    for (var k = 0u; k < pair.many && loads < LOADS; k++) {
      let t = touch[p * EACH + k]; let shock = pair.blow / f32(pair.many); let hits = shock > length(t.press); let f = back(b.turn, select(t.press.xyz, t.way * shock, hits) * select(-1f, 1f, first)); let x = select(t.two, t.one, first);
      at[loads] = x; by[loads] = f; loads++; hit = hit || hits; all += f; mid += x * length(f); sum += length(f); force += f; twist += cross(x, f);
    }
    if (length(all) > most) { most = length(all); way = all / most; spot = mid / sum; patch_ = vec2u(from_, loads); tough = select(1f, sudden(pair.lasts, tires), hit); }
  }
  if (most <= 0) { return; }
  let s = stuff[u32(b.kind) * 2u]; stiff = stuff[u32(b.kind) * 2u + 1u].x; take(b); pace = force * b.light; spins = spun(b, twist); piece = whole; let own = bulkOf(); bulk = own.volume; dense = 1 / (b.light * bulk);
  even = meanOf(own);
  // Изгиб, сдвиг и кручение – поперёк осей тела; раскол – вдоль самого сильного удара.
  let long = axisOf(b, vec3f(0)); let wide = axisOf(b, long); var axes = array<vec3f, 3>(long, wide, cross(long, wide)); var weak = Weak(); var joules = 0f;
  for (var a = 0u; a < 3u; a++) { let all = sweep(axes[a]); if (all.worst.pulls > weak.pulls) { weak = turnedOf(all, axes[a]); joules = all.joules; } }
  let along = sweep(way); let w = split_(way, spot, min(along.squeeze, most), patch_); if (w.pulls > weak.pulls) { weak = w; joules = along.joules; }
  // Рвётся, когда растяжение дошло до прочности и запасённого хватает заплатить за трещину (Griffith, 1920). Сила росла с нуля, поэтому запас – тот, что был в этот миг, а не в конце удара.
  let holds = s.y * tough; let cost = weak.area * s.w; if (weak.pulls <= holds || joules < cost) { return; }
  let ends = spanOf(weak.plane.xyz); let part = holds / weak.pulls;
  fate[i] = Fate(weak.plane, vec2f(weak.plane.w - ends.x, ends.y - weak.plane.w), max(joules * part * part, cost), 1u, weak.spot, 0f, weak.across, 0f); atomicAdd(&crowd.due, 1u);
}
