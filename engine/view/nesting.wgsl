// Раскладывает тела по клеткам для луча.
override task = 0u; // 0 – вытряхнуть, 1 – разложить
@group(0) @binding(15) var<storage, read> body: array<Body>;
@group(0) @binding(16) var<storage, read> shape: array<vec4f>;
@group(0) @binding(17) var<storage, read_write> nest: array<atomic<u32>>;
fn put(list: u32, i: u32) { let e = atomicAdd(&nest[0], 1u) + 1u; if (e > ENTRIES) { return; } atomicStore(&nest[LISTS + e * 2u], i); atomicStore(&nest[LISTS + e * 2u + 1u], atomicExchange(&nest[list], e)); }
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  if (task == 0) { if (id.x < LISTS) { atomicStore(&nest[id.x], 0u); } return; }
  let i = id.x; if (i >= arrayLength(&body)) { return; } let b = body[i]; if (b.alive == 0 || b.light == 0) { return; }
  let cell = nestCell(); let low = floor((b.at - b.reach) / cell); let high = floor((b.at + b.reach) / cell);
  if (any(low < vec3f(0)) || any(high >= vec3f(NEST))) { put(1u, i); }
  let from_ = vec3u(clamp(low, vec3f(0), vec3f(NEST))); let to = vec3u(clamp(high + 1, vec3f(0), vec3f(NEST))); let far = length(cell) / 2;
  for (var z = from_.z; z < to.z; z++) { for (var y = from_.y; y < to.y; y++) { for (var x = from_.x; x < to.x; x++) {
    let c = vec3u(x, y, z); let o = (vec3f(c) + 0.5) * cell - b.at; if (length(o) > b.reach + far) { continue; }
    let q = back(b.turn, o); var out = false; for (var k = 0u; k < b.planes.y && !out; k++) { let s = shape[b.planes.x + k]; out = dot(s.xyz, q) - s.w > far; } if (!out) { put(nestAt(c), i); }
  } } }
}
