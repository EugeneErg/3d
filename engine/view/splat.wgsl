@group(0) @binding(2) var<storage, read> place: array<vec4f>;
@group(0) @binding(3) var<storage, read> mixes: array<f32>; // по двенадцать чисел: восемь масс, тепло, застыла ли
@group(0) @binding(4) var<storage, read> seen: array<vec4f>;
@group(0) @binding(5) var<storage, read> room: array<vec4f>; // x: 1 – стенка
fn put(i: u32, v: f32) { atomicAdd(&heap[i], i32(round(v * ONE))); }
// Видна ли частица и так, как часть большой воды.
fn drowned(x: vec3f) -> bool {
  let g = clamp(x / field.size - 0.5, vec3f(0), vec3f(field.cells) - 1.001); let b = vec3u(g); let f = g - vec3f(b); let m = field.cells + 1u; var s = 0f;
  for (var k = 0u; k < 8u; k++) { let o = vec3u(k & 1u, (k >> 1u) & 1u, k >> 2u); let w = mix(1 - f, f, vec3f(o)); let q = min(b + o, field.cells - 1u); s += w.x * w.y * w.z * seen[q.x + m.x * (q.y + m.y * q.z)].w; }
  return s > 0.5;
}
fn lay(x: vec3f, firm: bool, grain: f32, alien: f32) {
  let c = vec3i(floor(x));
  for (var k = 0; k < 27; k++) {
    let q = c + vec3i(k % 3, (k / 3) % 3, k / 9) - 1; if (any(q < vec3i(0)) || any(q >= vec3i(many()))) { continue; }
    let to = x - vec3f(q) - 0.5; let near = 1 - dot(to, to) / 2.25; if (near <= 0) { continue; }
    let w = near * near * near; let i = spot(vec3u(q)) + select(6u, 0u, firm);
    put(i, w); for (var a = 0u; a < 3u; a++) { put(i + 1u + a, w * to[a]); }
    if (firm) { put(i + 4u, w * grain); put(i + 5u, w * alien); }
  }
}
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; if (p >= field.count || place[p].y < -500) { return; }
  let firm = mixes[p * 12u + 9u] > 0; if (!firm && drowned(place[p].xyz)) { return; }
  var all = 0f; var main_ = 0f; for (var k = 0u; k < 8u; k++) { let kg = mixes[p * 12u + k]; all += kg; main_ += kg * field.main[k / 4u][k % 4u]; }
  if (all <= 0) { return; }
  let x = place[p].xyz / field.size * f32(field.fine); var luck = p * 747796405u + 2891336453u; luck = ((luck >> ((luck >> 28u) + 4u)) ^ luck) * 277803737u; let grain = f32(((luck >> 22u) ^ luck) & 1023u) / 1023f; // PCG (O'Neill, 2014)
  let alien = 1 - main_ / all; lay(x, firm, grain, alien);
  // У стенки вещество продолжается своим отражением: иначе поверхность не доходила бы до стенки и рвалась пятнами.
  let own = vec3i(floor(place[p].xyz / field.size)); let m = vec3i(field.cells) + 1; let fine = f32(field.fine);
  for (var a = 0u; a < 3u; a++) { for (var s = 0; s < 2; s++) {
    var q = own; q[a] += s * 2 - 1; if (any(q < vec3i(0)) || any(q >= vec3i(field.cells)) || room[q.x + m.x * (q.y + m.y * q.z)].x != 1) { continue; }
    let face = f32(own[a] + s) * fine; if (abs(x[a] - face) > 1.5) { continue; } var twin = x; twin[a] = 2 * face - x[a]; lay(twin, firm, grain, alien);
  } }
}
