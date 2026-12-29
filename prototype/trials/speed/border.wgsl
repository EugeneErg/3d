// Граница двух частей: порвалась ли, что держит. Закон – ../crack.h. Напряжение частей – с прошлого шага, раскрытие – нынешнее.
@group(0) @binding(1) var<storage, read> borders: array<Border>;
@group(0) @binding(2) var<storage, read> slots: array<vec4u>;
@group(0) @binding(3) var<storage, read> shift: array<vec4f>;
@group(0) @binding(4) var<storage, read> speed: array<vec4f>;
@group(0) @binding(5) var<storage, read> stress: array<Stress>;
@group(0) @binding(6) var<storage, read_write> crack: array<Crack>;
@group(0) @binding(7) var<storage, read> web: array<u32>;
@group(0) @binding(8) var<storage, read_write> dirty: array<atomic<u32>>;
fn on(s: Stress, n: vec3f) -> vec3f { return vec3f(dot(vec3f(s.flat.x, s.side.x, s.side.y), n), dot(vec3f(s.side.x, s.flat.y, s.side.z), n), dot(vec3f(s.side.y, s.side.z, s.flat.z), n)); }
// Что рядом в той же плоскости: 0 – целое, 1 – трещина раскрывается, 2 – раскрылась. Узлы помнят это с прошлого шага, поэтому порядок обхода на ответ не влияет.
fn beside(b: Border) -> u32 {
  var most = 0u; for (var k = 0; k < 3; k++) { let from_ = web[b.nodes[k] * 2u]; let many = web[b.nodes[k] * 2u + 1u]; for (var j = 0u; j < many; j++) { let w = web[from_ + j * 2u + 1u]; if (w > most && abs(dot(borders[web[from_ + j * 2u] >> 10u].out, b.out)) > 0.7) { most = w; } } }
  return most;
}
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let i = id.x; if (i >= arrayLength(&borders)) { return; } var c = crack[i]; if (c.state == PARTED) { return; } let b = borders[i]; let p = slots[b.one]; let q = slots[b.two];
  var x: array<vec3f, 3>; var gap = vec3f(0); var slip = vec3f(0);
  for (var k = 0u; k < 3u; k++) { let a = p[(b.ends.x >> (k * 2u)) & 3u]; let d = q[(b.ends.y >> (k * 2u)) & 3u]; x[k] = shift[a].xyz; gap += (shift[d].xyz - x[k]) / 3; slip += (speed[d].xyz - speed[a].xyz) / 3; }
  let n = normalize(cross(b.along + x[1] - x[0], b.across + x[2] - x[0]));
  if (c.state == WHOLE) {
    let one = stress[b.one]; let two = stress[b.two]; let t = (on(one, n) + on(two, n)) / 2; let along = dot(t, n); let now = (along + length(vec2f(along, length(t - n * along)))) / 2; if (now <= 0) { return; }
    var limit = b.holds; if (along > 0 && max(one.flat.w, two.flat.w) > world.draws) { limit = min(limit, now); }
    else if (along > 0 && now < limit) { let sharp = min(world.tears, sqrt(world.young * world.cracks / b.wide)); if (now >= sharp) { let near = beside(b); if (near == GONE) { limit = min(limit, sharp); } else if (near == OPENS) { limit = min(limit, world.tears); } } }
    if (now < limit) { return; }
    crack[i] = Crack(t, now, t * b.area / 3, 0f, OPENS, 0u, 0u, 0u); for (var k = 0; k < 3; k++) { atomicStore(&dirty[b.nodes[k]], 1u); } return;
  }
  let along = dot(gap, n); let all = gap - n * min(along, 0f); let wide = length(all); let end = 2 * world.cracks / c.holds; var t = vec3f(0);
  if (c.state == OPENS) { c.most = max(c.most, wide); if (c.most >= end) { c.state = GONE; for (var k = 0; k < 3; k++) { atomicStore(&dirty[b.nodes[k]], 1u); } } else { let k = c.holds * (1 - c.most / end); if (c.most > 1e-3 * end) { t = all * (k / c.most); } else { t = c.first * (k / length(c.first)); } } }
  if (c.state == GONE && (length(gap) > 0.1 * b.wide || stress[b.one].side.w == 0 || stress[b.two].side.w == 0)) { c.state = PARTED; }
  if (c.state != PARTED && along < 0) { let press = -along * world.young / b.wide; let rub = slip - n * dot(slip, n); let v = length(rub); t -= n * press; if (v > 0) { t += rub * (world.rubs * press * min(1f, v / world.full) / v); } }
  c.pull = t * b.area / 3; crack[i] = c;
}
