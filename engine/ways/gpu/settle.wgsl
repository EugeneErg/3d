// Из накопленного – скорость на гранях, наполненность и вид клетки. Заодно накопитель обнуляется.
@group(0) @binding(2) var<storage, read_write> seen: array<vec4f>; // чужой газ, свой пар, лёгкость
@group(0) @binding(3) var<storage, read_write> pile: array<atomic<i32>>;
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;   // скорость, наполненность
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>; // скорость до шага, вид клетки
@group(0) @binding(8) var<storage, read_write> room: array<vec4f>;
fn take(i: u32) -> f32 { return f32(atomicExchange(&pile[i], 0)) / 65536f; }

@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c > world.cells)) { return; }
  let i = node(c);
  var u = vec3f(0); var has = vec3f(0);
  for (var a = 0u; a < 3u; a++) {
    let m = take(i * 24u + a); let w = take(i * 24u + 3u + a);
    if (w > 0.0001) { u[a] = m / w; has[a] = 1f; }
  }
  let full = take(i * 24u + 6u) / world.rest;
  let marks = atomicExchange(&pile[i * 24u + 7u], 0);
  var kind = select(AIR, LIQUID, marks > 0);
  if (any(c == world.cells) || room[i].x == 1) { kind = SOLID; } else if (room[i].x == 2) { kind = OUTSIDE; }
  before[i] = vec4f(u, kind);
  var v = vec3f(0);
  for (var a = 0u; a < 3u; a++) {
    let x = (vec3f(c) + 0.5) * world.size; var y = x; y[a] -= world.size;
    // Тёплое и пузырчатое легче: тяжесть тянет его слабее.
    let one = seen[i].z; let two = seen[i - min(stride()[a], i)].z;
    let light = select(max(one, two), 0.5 * (one + two), one > 0 && two > 0);
    v[a] = u[a] + (height(y) - height(x)) / world.size * (1 - light) * world.dt;
  }
  if (world.handRadius > 0) {
    // Рука тянется вдоль взгляда и задевает всё, что под ней видно. Она толкает с конечной силой, а не назначает скорость.
    for (var a = 0u; a < 3u; a++) {
      var x = (vec3f(c) + 0.5) * world.size; x[a] -= 0.5 * world.size;
      let d = length(cross(x - world.hand.xyz, world.handWay.xyz)) / world.handRadius;
      let most = world.handWay.w * world.dt;
      if (d < 1) { v[a] += (1 - d * d) * clamp(world.handSpeed[a] - v[a], -most, most); }
    }
  }
  flow[i] = vec4f(v * has, full);
}
