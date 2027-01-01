// Кто застыл сам по себе: процессор найдёт ему тело.
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let i = id.x; if (i >= world.count || left_(place[i]) || mixes[i].apart > 0) { return; } var m = mixes[i]; if (!stands(&m)) { return; }
  let n = atomicAdd(&told.many, 1u); if (n >= STRAYS) { return; } let x = place[i].xyz; let t = denseWarmth(&m); var wall = 0u;
  // У стенки – значит, до неё ближе, чем до следующей частицы.
  for (var a = 0u; a < 3u; a++) { for (var s = -1f; s < 2; s += 2) { var y = x; y[a] += s * world.size / 2; if (any(y < vec3f(0)) || any(y >= vec3f(world.cells) * world.size)) { continue; } if (room[node(cellOf(y))].x == 1) { wall = 1u; } } }
  told.stray[n] = Stray(x, chief(&m), vec3f(motion[i * 3u].x, motion[i * 3u + 1u].x, motion[i * 3u + 2u].x), i, ownBulk(&m, t), t, wall, 0u);
}
