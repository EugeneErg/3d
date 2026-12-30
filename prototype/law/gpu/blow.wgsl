// Удар пары тел на видеокарте. Закон один, способов запуска два: выбирает страница, под карту (card.ts, bench.ts).
// Закон, грани и касания те же, что в ../law.hpp, ../joint.hpp, ../meet.hpp. Трещин здесь нет: это замер.
// PAIR-постоянные (BLOCKS, SEAMS, SKINS, PATCHES, PLANES, STEPS, SIZE) подставляет страница.
struct Still { rest: vec3f, mass: f32, lazy: mat3x3f, volume: f32, reach: f32, grips: f32, body: u32, planes: u32, faces: u32, links: u32, linked: u32, bare: u32 }
struct Live { moved: vec3f, flowed: f32, v: vec3f, firm: f32, bent: mat3x3f, df: mat3x3f, slack: mat3x3f, load: mat3x3f, up: mat3x3f, back: mat3x3f }  // up – перевёрнутая обратная к форме с гранями; back – обратная к форме блока
struct SeamStill { at_a: vec3f, area: f32, at_b: vec3f, firm: f32, normal: vec3f, a: u32, spread: mat3x3f, b: u32 }
struct SeamLive { gap: vec3f, crept: vec3f, force: vec3f, tilt: mat3x3f, bent: mat3x3f, turn: mat3x3f, drag: mat3x3f }
struct SkinStill { at: vec3f, area: f32, firm: f32, block: u32, patch_: u32 }
struct SkinLive { bent: vec3f, skew: f32, out: vec3f, block: u32, face: u32 }  // block – номер плюс один, 0 – не касается
struct Tie { turn: array<mat3x3f, 2>, shift: array<vec4f, 2>, shear: f32, bulk: f32, reach: f32, firm: f32, hardens: f32, power: f32, leans: f32, rubs: f32, pace: f32 }
@group(0) @binding(0) var<storage, read> still: array<Still>;
@group(0) @binding(1) var<storage, read_write> live: array<Live>;
@group(0) @binding(2) var<storage, read> seamStill: array<SeamStill>;
@group(0) @binding(3) var<storage, read_write> seamLive: array<SeamLive>;
@group(0) @binding(4) var<storage, read> flat_: array<vec4f>;  // плоскости, связи блоков с гранями, лоскуты
@group(0) @binding(5) var<storage, read> skinStill: array<SkinStill>;
@group(0) @binding(6) var<storage, read_write> skinLive: array<SkinLive>;
@group(0) @binding(7) var<storage, read_write> sums: array<atomic<i32>>;  // на пару: по 12 на блок, спешка, по 3 слова на лоскут
@group(0) @binding(8) var<uniform> tie: Tie;
const LINKS = PLANES; const FLAPS = PLANES + SEAMS * 2u; const FLAT = FLAPS + PATCHES * 2u; const HURRY = BLOCKS * 12u; const NEAR = HURRY + 1u; const SUMS = NEAR + PATCHES * 3u;
const FORCE = 100.0; const PULL = 1e4;  // долей в ньютоне и ньютон-метре: сумма целыми не зависит от порядка
const ROUGH = 1e-5; const SLIT = 3e-4;

fn det3(m: mat3x3f) -> f32 { return dot(m[0], cross(m[1], m[2])); }
fn upturned(m: mat3x3f) -> mat3x3f { let a = cross(m[1], m[2]); let by = 1.0 / dot(m[0], a); return mat3x3f(a * by, cross(m[2], m[0]) * by, cross(m[0], m[1]) * by); }
fn outer(a: vec3f, b: vec3f) -> mat3x3f { return mat3x3f(a * b.x, a * b.y, a * b.z); }
fn dots(a: mat3x3f, b: mat3x3f) -> f32 { return dot(a[0], b[0]) + dot(a[1], b[1]) + dot(a[2], b[2]); }
fn one() -> mat3x3f { return mat3x3f(1, 0, 0, 0, 1, 0, 0, 0, 1); }
fn worked(flowed: f32) -> f32 { return tie.firm * pow(1.0 + flowed * tie.hardens, tie.power); }
fn holds(worked_: f32, press: f32) -> f32 { return max(worked_ + tie.leans * press, 0.05 * tie.firm); }

// Ответ вещества (../law.hpp, ask).
fn resist(b: ptr<function, Live>, whole: mat3x3f) -> f32 {
  let j = det3(whole); let even = 1.0 / pow(j, 2.0 / 3.0);
  var dev = whole * (*b).slack * transpose(whole) * even;
  let sum = dev[0][0] + dev[1][1] + dev[2][2];
  dev -= one() * (sum / 3.0);
  let size = sqrt(dots(dev, dev)); let third = sqrt(2.0 / 3.0);
  let mu = tie.shear * tie.reach / max(tie.reach - (sum - 3.0), 1e-3 * tie.reach); let press = -tie.bulk * (j * j - 1.0) / 2.0;
  if (mu * size > third * holds((*b).firm, press)) {
    let stiff = 2.0 * mu * sum / 3.0;
    var slip = max(mu * size - third * holds((*b).firm, press), 0.0) / stiff;
    for (var k = 0; k < 2; k++) {
      let flowed = (*b).flowed + third * slip; let limit = worked(flowed);
      let wrong = mu * size - stiff * slip - third * holds(limit, press);
      slip = max(slip + wrong / (stiff + third * third * limit * tie.power * tie.hardens / (1.0 + flowed * tie.hardens)), 0.0);
    }
    dev = dev * max(1.0 - stiff * slip / (mu * size), 0.0);
    (*b).flowed += third * slip; (*b).firm = worked((*b).flowed);
    let bent = dots(dev, dev) / 2.0; let last = det3(dev);
    var mean = 1.0;
    for (var k = 0; k < 4; k++) { mean -= (mean * mean * mean - bent * mean + last - 1.0) / (3.0 * mean * mean - bent); }
    let back = transpose(upturned(whole));
    (*b).slack = back * (dev + one() * mean) * transpose(back) * (1.0 / even);
  }
  (*b).up = upturned(whole);
  (*b).load = (dev * mu - one() * press) * (*b).up;
  let rows = transpose((*b).up); // наибольшая строка обратной – самое тонкое место
  return sqrt(max(dot(rows[0], rows[0]), max(dot(rows[1], rows[1]), dot(rows[2], rows[2]))) * mu / tie.shear);
}

fn hold(p: u32, s: u32) {
  let q = seamStill[p * SEAMS + s]; let a = live[p * BLOCKS + q.a]; let b = live[p * BLOCKS + q.b]; var g = seamLive[p * SEAMS + s];
  let n = normalize(a.up * q.normal); let pulls = (a.load * q.normal + b.load * q.normal) * 0.5;
  let limit = 0.57735027 * ((a.firm + b.firm) / 2.0 + tie.leans * max(0.0, -dot(pulls, n)));
  let turn = one() + a.bent;
  var calms = g.gap - turn * g.crept; var leans = g.tilt - turn * g.bent; var part = leans * q.spread;
  let much = sqrt(dot(calms, calms) + dots(part, leans)) * q.firm;
  if (much > limit) {
    let keep = limit / much; calms *= keep; leans = leans * keep; part = part * keep;
    g.crept = a.back * (g.gap - calms); g.bent = a.back * (g.tilt - leans);
  }
  let k = q.firm * q.area;
  g.force = (pulls + calms * q.firm) * q.area; g.turn = part * k;
  g.drag = part * transpose(g.bent) * k + outer(calms, g.crept) * k;
  seamLive[p * SEAMS + s] = g;
}

fn push(p: u32, block: u32, at: vec3f, f: vec3f) {
  let i = p * SUMS + block * 12u; let m = outer(f, at);
  for (var k = 0u; k < 3u; k++) {
    atomicAdd(&sums[i + k], i32(round(f[k] * FORCE)));
    for (var c = 0u; c < 3u; c++) { atomicAdd(&sums[i + 3u + c * 3u + k], i32(round(m[c][k] * PULL))); }
  }
}

// Какие блоки другого тела рядом с лоскутом.
fn scout(p: u32, k: u32) {
  let at = flat_[p * FLAT + FLAPS + k * 2u]; let who = bitcast<vec4u>(flat_[p * FLAT + FLAPS + k * 2u + 1u]);
  let q = still[p * BLOCKS + who.x]; let b = live[p * BLOCKS + who.x]; let e = q.body;
  let f = one() + b.bent; let mid = tie.turn[e] * (q.rest + b.moved + f * at.xyz) + tie.shift[e].xyz; let wide = at.w * sqrt(dots(f, f));
  var near = vec3u();
  for (var o = 0u; o < BLOCKS; o++) {
    let c = still[p * BLOCKS + o];
    if (c.body == e || c.bare == 0u) { continue; }
    let m = live[p * BLOCKS + o]; let h = one() + m.bent; let far = distance(mid, c.rest + m.moved);
    if (far < c.reach * sqrt(dots(h, h)) + wide) { near[o / 32u] |= 1u << (o % 32u); }
  }
  for (var w = 0u; w < 3u; w++) { atomicStore(&sums[p * SUMS + NEAR + k * 3u + w], bitcast<i32>(near[w])); }
}

struct Near { deep: f32, normal: vec3f }
fn plane(p: u32, c: Still, back: mat3x3f, f: u32, y: vec3f) -> Near { let w = flat_[p * FLAT + c.planes + f]; let up = transpose(back) * w.xyz; let size = length(up); return Near((w.w - dot(w.xyz, y)) / size, up / size); }

fn touch(p: u32, k: u32, dt: f32) {
  let s = skinStill[p * SKINS + k]; let at = p * SKINS + k;
  var near: vec3u; for (var w = 0u; w < 3u; w++) { near[w] = bitcast<u32>(atomicLoad(&sums[p * SUMS + NEAR + s.patch_ * 3u + w])); }
  var t = skinLive[at];
  if (all(near == vec3u())) { if (t.block > 0u) { skinLive[at] = SkinLive(); } return; }
  let q = still[p * BLOCKS + s.block]; let b = live[p * BLOCKS + s.block]; let e = q.body; let turn = tie.turn[e];
  let x = turn * (q.rest + b.moved + s.at + b.bent * s.at) + tie.shift[e].xyz;
  for (var w = 0u; w < 3u; w++) {
    var bits = near[w];
    while (bits != 0u) {
      let o = w * 32u + firstTrailingBit(bits); bits &= bits - 1u;
      let c = still[p * BLOCKS + o]; let m = live[p * BLOCKS + o];
      let y = m.back * (x - c.rest - m.moved);
      if (dot(y, y) > c.reach * c.reach * 1.001) { continue; }
      var inside = true;
      for (var f = 0u; f < c.faces && inside; f++) { let l = flat_[p * FLAT + c.planes + f]; inside = dot(l.xyz, y) - l.w < select(SLIT, 0.0, f < c.bare); }
      if (!inside) { continue; }
      let rush = turn * (b.v + b.df * s.at) - (m.v + m.df * y); let slide = m.back * rush;
      var best = -1e30; var hit = Near(); var face = 0u;
      for (var f = 0u; f < c.bare; f++) {
        let now = plane(p, c, m.back, f, y); let slope = -dot(flat_[p * FLAT + c.planes + f].xyz, slide);
        let fits = select(-now.deep / max(slope, 1e-6), dot(now.normal, t.out), t.block > 0u);
        if (fits > best) { best = fits; hit = now; face = f; }
      }
      if (t.block == 0u) { t.skew = -hit.deep; }
      else if (t.block != o + 1u || t.face != face) { let w_ = still[p * BLOCKS + t.block - 1u]; let l = live[p * BLOCKS + t.block - 1u]; t.skew += plane(p, w_, l.back, t.face, l.back * (x - w_.rest - l.moved)).deep - hit.deep; }
      t.block = o + 1u; t.face = face; t.out = hit.normal;
      let foot = y + m.back * (hit.normal * hit.deep);
      let deep = hit.deep + t.skew;
      if (deep <= 0.0) { t.bent = vec3f(); skinLive[at] = t; return; }
      let fb = c.grips * s.area; let firm = s.firm * fb / (s.firm + fb); let n = hit.normal;
      t.bent += rush * dt; t.bent -= n * dot(t.bent, n);
      let sunk = select(deep * deep / (2.0 * ROUGH), deep - ROUGH / 2.0, deep > ROUGH); let far = length(t.bent); let limit = tie.rubs * sunk;
      if (far > limit) { t.bent *= limit / far; }
      let up = n * (firm * sunk); let f = up - t.bent * firm;
      push(p, o, foot, -up); push(p, o, y, t.bent * firm);
      push(p, s.block, s.at, transpose(turn) * f);
      skinLive[at] = t;
      return;
    }
  }
  if (t.block > 0u) { skinLive[at] = SkinLive(); }
}

// Фазы шага. Каждая считает одну грань, один блок, один лоскут или одну точку кожи; между фазами все должны дождаться друг друга.
fn sag(p: u32, s: u32) {
  let q = seamStill[p * SEAMS + s]; let i = p * BLOCKS + q.a; let j = p * BLOCKS + q.b;
  seamLive[p * SEAMS + s].gap = live[j].moved + live[j].bent * q.at_b - live[i].moved - live[i].bent * q.at_a;
  seamLive[p * SEAMS + s].tilt = live[j].bent - live[i].bent;
  if (s == 0u) { atomicStore(&sums[p * SUMS + HURRY], bitcast<i32>(1.0)); }
}
fn answer(p: u32, k: u32) {
  let c = still[p * BLOCKS + k]; var b = live[p * BLOCKS + k]; let f = one() + b.bent; var whole = f;
  for (var l = 0u; l < c.linked; l++) { let s = bitcast<vec4u>(flat_[p * FLAT + LINKS + c.links + l]).x; let q = seamStill[p * SEAMS + s]; whole += outer(seamLive[p * SEAMS + s].gap, q.normal) * (q.area / (2.0 * c.volume)); }
  let hurry = resist(&b, whole);
  b.back = transpose(upturned(f));
  live[p * BLOCKS + k] = b;
  atomicMax(&sums[p * SUMS + HURRY], bitcast<i32>(hurry));  // положительные числа по битам стоят в том же порядке
  for (var u = 0u; u < 12u; u++) { atomicStore(&sums[p * SUMS + k * 12u + u], 0); }
}
fn span(p: u32) -> f32 { return tie.pace / bitcast<f32>(atomicLoad(&sums[p * SUMS + HURRY])); }  // шаг по времени, с
fn carry(p: u32, k: u32, dt: f32) {
  let c = still[p * BLOCKS + k]; let i = p * SUMS + k * 12u; var b = live[p * BLOCKS + k];
  var force = vec3f(f32(atomicLoad(&sums[i])), f32(atomicLoad(&sums[i + 1u])), f32(atomicLoad(&sums[i + 2u]))) / FORCE;
  var pull = b.load * -c.volume;
  for (var u = 0u; u < 3u; u++) { pull[u] += vec3f(f32(atomicLoad(&sums[i + 3u + u * 3u])), f32(atomicLoad(&sums[i + 4u + u * 3u])), f32(atomicLoad(&sums[i + 5u + u * 3u]))) / PULL; }
  for (var l = 0u; l < c.linked; l++) {
    let s = bitcast<vec4u>(flat_[p * FLAT + LINKS + c.links + l]); let q = seamStill[p * SEAMS + s.x]; let g = seamLive[p * SEAMS + s.x];
    if (s.y == 0u) { force += g.force; pull += outer(g.force, q.at_a) + g.turn + g.drag; } else { force -= g.force; pull -= outer(g.force, q.at_b) + g.turn; }
  }
  b.v += force * (dt / c.mass); b.moved += b.v * dt;
  b.df += pull * c.lazy * dt; b.bent += b.df * dt;
  live[p * BLOCKS + k] = b;
}

// Способ первый: одна группа ведёт одну пару и делает STEPS шагов подряд. Быстрее там, где группа вмещает такую большую программу.
@compute @workgroup_size(SIZE) fn together(@builtin(workgroup_id) group: vec3u, @builtin(local_invocation_index) me: u32) {
  let p = group.x;
  for (var step = 0u; step < STEPS; step++) {
    for (var s = me; s < SEAMS; s += SIZE) { sag(p, s); }
    storageBarrier();
    for (var k = me; k < BLOCKS; k += SIZE) { answer(p, k); }
    storageBarrier();
    for (var s = me; s < SEAMS; s += SIZE) { hold(p, s); }
    for (var k = me; k < PATCHES; k += SIZE) { scout(p, k); }
    storageBarrier();
    let dt = span(p);
    for (var k = me; k < SKINS; k += SIZE) { touch(p, k, dt); }
    storageBarrier();
    for (var k = me; k < BLOCKS; k += SIZE) { carry(p, k, dt); }
    storageBarrier();
  }
}

// Способ второй: фаза – отдельный запуск, потоки разбирают работу всех пар сразу.
fn pairs() -> u32 { return arrayLength(&still) / BLOCKS; }
@compute @workgroup_size(SIZE) fn sags(@builtin(global_invocation_id) id: vec3u) { if (id.x < pairs() * SEAMS) { sag(id.x / SEAMS, id.x % SEAMS); } }
@compute @workgroup_size(SIZE) fn answers(@builtin(global_invocation_id) id: vec3u) { if (id.x < pairs() * BLOCKS) { answer(id.x / BLOCKS, id.x % BLOCKS); } }
@compute @workgroup_size(SIZE) fn holds_(@builtin(global_invocation_id) id: vec3u) { if (id.x < pairs() * SEAMS) { hold(id.x / SEAMS, id.x % SEAMS); } }
@compute @workgroup_size(SIZE) fn scouts(@builtin(global_invocation_id) id: vec3u) { if (id.x < pairs() * PATCHES) { scout(id.x / PATCHES, id.x % PATCHES); } }
@compute @workgroup_size(SIZE) fn touches(@builtin(global_invocation_id) id: vec3u) { if (id.x < pairs() * SKINS) { let p = id.x / SKINS; touch(p, id.x % SKINS, span(p)); } }
@compute @workgroup_size(SIZE) fn moves(@builtin(global_invocation_id) id: vec3u) { if (id.x < pairs() * BLOCKS) { let p = id.x / BLOCKS; carry(p, id.x % BLOCKS, span(p)); } }
