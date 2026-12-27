@compute @workgroup_size(8, 4, 4) fn main(@builtin(workgroup_id) w: vec3u, @builtin(local_invocation_id) id: vec3u) {
  let c = tileAt(tileCount() + w.x) + id;
  if (any(c >= world.cells)) { return; }
  let i = node(c); let me = before[i].w;
  if (me == AIR && label(i) > 0) { press[i] = kept(u32(label(i) - 1), PRESS); }
}
