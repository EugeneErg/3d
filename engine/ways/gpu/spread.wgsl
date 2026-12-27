@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); let me = before[i].w;
  if (me == AIR && label(i) > 0) { press[i] = kept(u32(label(i) - 1), PRESS); }
}
