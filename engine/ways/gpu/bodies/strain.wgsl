// Выдержит ли тело то, что на него сейчас давит. Звук успевает пробежать его за удар много раз, поэтому сила в каждом сечении – как в покое (Müller, 2001):
// половина тела едет вместе с целым, и чего ей для этого не хватает от касаний, то передаёт сечение (Umetani и Schmidt, 2013, по памяти).
const SLICES = 9u; const LOADS = 32u;
var<private> at: array<vec3f, LOADS>; var<private> by: array<vec3f, LOADS>;
// Главные оси тела: вдоль самой длинной его легче всего раскрутить.
fn spun(b: Body, v: vec3f) -> vec3f { return vec3f(b.ease.x * v.x + b.skew.x * v.y + b.skew.y * v.z, b.skew.x * v.x + b.ease.y * v.y + b.skew.z * v.z, b.skew.y * v.x + b.skew.z * v.y + b.ease.z * v.z); }
fn axisOf(b: Body, off: vec3f) -> vec3f { var v = normalize(vec3f(1, 0.8, 0.6) - off * dot(off, vec3f(1, 0.8, 0.6))); for (var k = 0; k < 24; k++) { var w = spun(b, v); w -= off * dot(w, off); v = normalize(w); } return v; }
@compute @workgroup_size(4) fn main(@builtin(global_invocation_id) id: vec3u) {
  if (id.x >= atomicLoad(&crowd.suspects)) { return; } let i = suspect[id.x]; let b = body[i];
  var loads = 0u; var hard = 0f; var tough = 1f; let tires = stuff[u32(b.kind) * 2u + 1u].z; var force = vec3f(0); var twist = vec3f(0); let n = many();
  for (var p = 0u; p < n; p++) {
    let pair = pairs.list[p]; if (pair.many == 0 || (pair.a != i && pair.b != i)) { continue; } let first = pair.a == i;
    for (var k = 0u; k < pair.many && loads < LOADS; k++) {
      let t = touch[p * EACH + k]; let shock = pair.blow / f32(pair.many); let hits = shock > length(t.press); let push = select(t.press.xyz, t.way * shock, hits) * select(-1f, 1f, first);
      at[loads] = select(t.two, t.one, first); by[loads] = back(b.turn, push); if (length(push) > hard) { hard = length(push); tough = select(1f, sudden(pair.lasts, tires), hits); } force += by[loads]; twist += cross(at[loads], by[loads]); loads++;
    }
  }
  if (loads == 0) { return; }
  let s = stuff[u32(b.kind) * 2u]; let stiff = stuff[u32(b.kind) * 2u + 1u].x; take(b); let pace = force * b.light; let spins = spun(b, twist);
  piece = whole; let all = bulkOf(); let dense = 1 / (b.light * all.volume); let long = axisOf(b, vec3f(0)); let wide = axisOf(b, long); var axes = array<vec3f, 3>(long, wide, cross(long, wide)); // плотность тела
  var most = 0f; var joules = 0f; var where_ = vec4f(0); var ends = vec2f(0); var cost = 0f; var from_ = vec3f(0); var across = vec3f(0);
  for (var a = 0u; a < 3u; a++) {
    let n = axes[a]; var low = 1e9; var high = -1e9; for (var k = 0u; k < b.corners.y; k++) { let d = dot(n, shape[b.corners.x + k].xyz); low = min(low, d); high = max(high, d); }
    var peak = 0f; var sum = 0f; var spot = 0f; var wound = 0f; var worn = vec3f(0); var even = vec3f(0); let step = (high - low) / f32(SLICES + 1u);
    for (var k = 1u; k <= SLICES; k++) {
      let far = low + step * f32(k); if (!slice(vec4f(n, far), 1f, 1e-5 * b.reach)) { continue; }
      let c = piece.faces - 1u; let u = aside(n); let v = cross(n, u); let o = piece.ring[c][0]; var area = 0f; var mid = vec2f(0); var two = vec3f(0);
      for (var j = 1u; j + 1u < piece.size[c]; j++) { let x = piece.ring[c][j] - o; let y = piece.ring[c][j + 1u] - o; let p = vec2f(dot(x, u), dot(x, v)); let q = vec2f(dot(y, u), dot(y, v)); let t = (p.x * q.y - p.y * q.x) / 2; area += t; mid += t * (p + q) / 3; let m = p + q; two += t / 12 * (vec3f(m * m, m.x * m.y) + vec3f(p * p, p.x * p.y) + vec3f(q * q, q.x * q.y)); }
      if (area <= 0) { continue; } mid /= area; let cut = Section(area, two.x - area * mid.x * mid.x, two.y - area * mid.y * mid.y, two.z - area * mid.x * mid.y); let heart = o + u * mid.x + v * mid.y;
      let h = bulkOf(); let mass = h.volume * dense; let lazy = vec3f(h.spread.y + h.spread.z, h.spread.x + h.spread.z, h.spread.x + h.spread.y) * dense; let mixed = -h.skew * dense;
      let goes = mass * (pace + cross(spins, h.middle)); var pull = goes; var bend = cross(h.middle - heart, goes) + vec3f(lazy.x * spins.x + mixed.x * spins.y + mixed.y * spins.z, mixed.x * spins.x + lazy.y * spins.y + mixed.z * spins.z, mixed.y * spins.x + mixed.z * spins.y + lazy.z * spins.z);
      for (var j = 0u; j < loads; j++) { if (dot(n, at[j]) <= far) { pull -= by[j]; bend -= cross(at[j] - heart, by[j]); } }
      let along = dot(pull, n); let slide = length(pull - n * along); let g = slope(cut, vec2f(dot(bend, u), dot(bend, v))); let spin = abs(dot(bend, n)); var worst = 0f; var tip = vec3f(0);
      for (var j = 0u; j < piece.size[c]; j++) { let r = piece.ring[c][j] - heart; let pulls = mostOf(along / area + g.x * dot(r, u) + g.y * dot(r, v), 1.5 * slide / area + spin * length(r) / (cut.xx + cut.yy)); if (pulls > worst) { worst = pulls; tip = piece.ring[c][j]; } }
      sum += joulesOf(cut, g, along, slide, stiff) * step; if (worst > peak) { peak = worst; spot = far; wound = area; worn = tip; even = select(u, u * g.y - v * g.x, dot(g, g) > 0); }
    }
    if (peak > most) { most = peak; joules = sum; where_ = vec4f(n, spot); ends = vec2f(spot - low, high - spot); cost = wound * s.w; from_ = worn; across = normalize(even); }
  }
  // Рвётся, когда растяжение дошло до прочности и запасённого хватает заплатить за трещину (Griffith, 1920). Сила росла с нуля, поэтому запас – тот, что был в этот миг, а не в конце удара.
  let holds = s.y * tough;
  if (most > holds && joules >= cost) { fate[i] = Fate(where_, ends, max(joules * holds * holds / (most * most), cost), 1u, from_, 0f, across, 0f); atomicAdd(&crowd.due, 1u); }
}
