// Трение тянет тело целиком. Слои жидкости вокруг него уже нашли свои скорости, и теперь тело выбирает ход и вращение, при которых потерь меньше всего (Takahashi и Lin, 2019).
// Потом слои снова ищут свои, и так по очереди: каждый раз потерь меньше, чем было, поэтому ответ не расходится, как бы лёгок ни был кусок и как бы густа ни была жидкость.
// Тянули бы каждую грань порознь – край уступал бы, а масса внутри его не держала: шар в мёде тонул вдвое быстрее, чем в жизни.
override task = 0;
// С чего начинают: тело идёт так, как вело бы его всё, кроме трения. Давление – прошлое, как и у слоёв.
fn begin(r: u32) {
  var v = vector(r, SPEED); var w = vector(r, SPIN); let pace = world.dt / world.size;
  if (weightOf(i32(r) + 1) != HEAVY) { v += vector(r, PROP) + pull((origin(r) + vector(r, COM)) * world.size) * world.dt * pace + vector(r, GIVEN); w += vector(r, GIVEN + 3u); }
  store3(r, START, v); store3(r, START + 3u, w); store3(r, HAUL, v); store3(r, HAUL + 3u, w); for (var k = 0u; k < 2u * SUMS_; k++) { atomicStore(&clump[body(r, TIES + k)], 0); }
}
// Тело выбирает ход и вращение. Оба сразу по одним и тем же слоям: вдвоём они к ответу только приближаются.
fn choose(r: u32) {
  let tied = three(r, 0u); let miss = three(r, 3u); let twist = three(r, 6u) * REACH; let own = three(r, 9u) * REACH * REACH; let side = three(r, 12u) * REACH * REACH; let m = float(r, KG);
  let v = vector(r, HAUL); let w = vector(r, HAUL + 3u); store3(r, HAUL, v + (miss + m * (vector(r, START) - v)) / (m + tied));
  // (1 + L·N) прибавка = L·недостача + (w₀ − w), L – обращённый момент инерции.
  let a = eased(r, vec3f(own.x, side.x, side.z)) + vec3f(1, 0, 0); let b = eased(r, vec3f(side.x, own.y, side.y)) + vec3f(0, 1, 0); let d = eased(r, vec3f(side.z, side.y, own.z)) + vec3f(0, 0, 1); let to = eased(r, twist) + vector(r, START + 3u) - w;
  let whole = dot(a, cross(b, d)); store3(r, HAUL + 3u, w + vec3f(dot(to, cross(b, d)), dot(a, cross(to, d)), dot(a, cross(b, to))) / whole);
}
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let r = id.x; if (r >= BODIES) { return; } let weight = weightOf(i32(r) + 1); if (weight == 0) { return; }
  if (task == 0) { begin(r); } else if (weight != HEAVY) { choose(r); }
}
