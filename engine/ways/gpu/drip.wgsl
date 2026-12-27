// Росы набралось на целую частицу – срывается капля.
@group(0) @binding(1) var<storage, read_write> place: array<vec4f>;
@group(0) @binding(2) var<storage, read_write> motion: array<vec4f>;
@group(0) @binding(3) var<storage, read_write> pile: array<atomic<i32>>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> stuff: array<vec4f>;
@group(0) @binding(8) var<storage, read_write> room: array<vec4f>;
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c);
  if (before[i].w == AIR) { room[i].z -= f32(atomicLoad(&pile[i * 24u + 14u])) / 1048576f; } // что натекло от соседей
  if (before[i].w != AIR || room[i].z > -1 || world.spares == 0u) { return; }
  var seed = i * 2654435761u + u32(world.time * 1000) * 40503u;
  for (var k = 0; k < 12; k++) {
    seed = seed * 747796405u + 2891336453u;
    let free = (seed >> 8u) % world.spares; let p = world.count - world.spares + free;
    if (place[p].y > -500) { continue; }
    if (atomicAdd(&pile[(free / 3u) * 24u + 21u + free % 3u], 1) != 0) { continue; } // место уже занял другой
    place[p] = vec4f((vec3f(c) + 0.5) * world.size, 0);
    for (var a = 0u; a < 3u; a++) { motion[p * 3u + a] = vec4f(0); }
    stuff[p] = vec4f(world.fusion + (world.chill - world.melts) * world.heatLiquid, 1, 0, 0);
    room[i].z += 1; return;
  }
}
