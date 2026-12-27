// Роса не лежит слоем: по стенке стекает вниз, под крышкой сползается в капли, одну на пятачок в пять клеток.
@group(0) @binding(3) var<storage, read_write> pile: array<atomic<i32>>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(8) var<storage, read_write> room: array<vec4f>;
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c);
  if (before[i].w != AIR || room[i].z >= 0) { return; }
  let q = vec3i(c); let top = c.y + 2u == world.cells.y; let g = pull((vec3f(c) + 0.5) * world.size);
  var to = q;
  if (top || length(g) < 0.01) {
    let mid = q / 5 * 5 + 2;
    if (q.x != mid.x) { to.x += sign(mid.x - q.x); } else if (q.z != mid.z) { to.z += sign(mid.z - q.z); }
  } else {
    let a = abs(g);
    if (a.y >= a.x && a.y >= a.z) { to.y += i32(sign(g.y)); } else if (a.x >= a.z) { to.x += i32(sign(g.x)); } else { to.z += i32(sign(g.z)); }
  }
  if (any(to != q) && all(to >= vec3i(0)) && all(to < vec3i(world.cells))) {
    let j = node(vec3u(to));
    if (before[j].w != AIR) { return; }
    let out = -room[i].z * 0.08; // за секунду проходит сантиметров десять
    room[i].z += out; atomicAdd(&pile[j * 24u + 14u], i32(out * 1048576f));
  }
}
